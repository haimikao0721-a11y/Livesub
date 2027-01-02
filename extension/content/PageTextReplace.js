let pageTextOriginals = [];
let pageTextBusy = false;
let pageReplaceActive = false;
let pageReplaceApplying = false;
let pageReplaceObserver = null;
let pageReplaceForward = new Map();
let pageReplaceBackward = new Map();
let pageReplaceSeen = new WeakSet();
let pageReplaceTimer = 0;
let pageReplaceScanBusy = false;
let pageReplaceScanAgain = false;

function NormalizePageText(text) {
  return (text || "").replace(/\s+/g, " ").trim();
}

function IsLiveSubNode(node) {
  const parent = node && node.parentElement;
  if (!parent) {
    return true;
  }
  return !!parent.closest("#livesub-subtitle-layer, #livesub-toggle-btn, .livesub-manga-cover, #livesub-page-status");
}

function IsSkippedTranslateNode(node) {
  const parent = node && node.parentElement;
  if (!parent) {
    return true;
  }
  return !!parent.closest("[translate='no'], .notranslate");
}

function IsVisibleTextParent(parent) {
  if (!parent) {
    return false;
  }
  const tag = parent.tagName;
  if (tag === "SCRIPT" || tag === "STYLE" || tag === "NOSCRIPT" || tag === "TEXTAREA" || tag === "INPUT" || tag === "SELECT" || tag === "OPTION") {
    return false;
  }
  const style = window.getComputedStyle(parent);
  if (style.display === "none" || style.visibility === "hidden" || style.opacity === "0") {
    return false;
  }
  const rect = parent.getBoundingClientRect();
  if (rect.width === 0 || rect.height === 0 || rect.bottom < 0 || rect.top > window.innerHeight) {
    return false;
  }
  return true;
}

function CollectVisibleTextNodes() {
  const nodes = [];
  if (!document.body) {
    return nodes;
  }
  const walker = document.createTreeWalker(document.body, NodeFilter.SHOW_TEXT);
  while (walker.nextNode()) {
    const node = walker.currentNode;
    const text = NormalizePageText(node.nodeValue);
    if (!text || text.length < 2) {
      continue;
    }
    if (IsLiveSubNode(node) || IsSkippedTranslateNode(node)) {
      continue;
    }
    if (!IsVisibleTextParent(node.parentElement)) {
      continue;
    }
    nodes.push(node);
  }
  return nodes;
}

function ShowPageStatus(text) {
  let status = document.getElementById("livesub-page-status");
  if (!status) {
    status = document.createElement("div");
    status.id = "livesub-page-status";
    status.style.position = "fixed";
    status.style.left = "16px";
    status.style.bottom = "16px";
    status.style.zIndex = "2147483646";
    status.style.background = "rgba(0,0,0,0.72)";
    status.style.color = "#fff";
    status.style.padding = "8px 10px";
    status.style.fontSize = "13px";
    status.style.maxWidth = "70%";
    document.documentElement.appendChild(status);
  }
  status.textContent = text;
}

function WriteNodeText(node, text) {
  const raw = node.nodeValue || "";
  const leading = (raw.match(/^\s*/) || [""])[0];
  const trailing = (raw.match(/\s*$/) || [""])[0];
  node.nodeValue = leading + text + trailing;
}

function RememberOriginal(node, raw) {
  if (!node || pageReplaceSeen.has(node)) {
    return;
  }
  pageReplaceSeen.add(node);
  pageTextOriginals.push({ node, text: raw });
}

function ApplyPageTranslations() {
  if (!pageReplaceActive || pageReplaceForward.size === 0) {
    return 0;
  }
  pageReplaceApplying = true;
  let changed = 0;
  try {
    CollectVisibleTextNodes().forEach((node) => {
      const current = NormalizePageText(node.nodeValue);
      const translated = pageReplaceForward.get(current);
      if (!translated || translated === current) {
        return;
      }
      RememberOriginal(node, node.nodeValue);
      WriteNodeText(node, translated);
      changed += 1;
    });
  } finally {
    pageReplaceApplying = false;
  }
  return changed;
}

function CountReplacedNodes() {
  let count = 0;
  CollectVisibleTextNodes().forEach((node) => {
    const current = NormalizePageText(node.nodeValue);
    if (pageReplaceBackward.has(current)) {
      count += 1;
    }
  });
  return count;
}

function SchedulePageReplaceScan() {
  if (!pageReplaceActive) {
    return;
  }
  if (pageReplaceTimer) {
    clearTimeout(pageReplaceTimer);
  }
  pageReplaceTimer = setTimeout(() => {
    pageReplaceTimer = 0;
    ScanAndTranslateNewText();
  }, 280);
}

function OnPageReplaceScroll() {
  SchedulePageReplaceScan();
}

async function ScanAndTranslateNewText() {
  if (!pageReplaceActive) {
    return;
  }
  if (pageReplaceScanBusy || pageTextBusy) {
    pageReplaceScanAgain = true;
    return;
  }
  pageReplaceScanBusy = true;
  try {
    ApplyPageTranslations();
    const pending = [];
    CollectVisibleTextNodes().forEach((node) => {
      const current = NormalizePageText(node.nodeValue);
      if (!current || current.length < 2) {
        return;
      }
      if (pageReplaceBackward.has(current) || pageReplaceForward.has(current)) {
        return;
      }
      pending.push({ node, text: current, raw: node.nodeValue });
    });
    if (pending.length === 0) {
      return;
    }
    const packed = UniqueTexts(pending.map((item) => item.text));
    const result = await chrome.runtime.sendMessage({
      type: "TranslateBatch",
      texts: packed.unique,
      sourceLang: "auto",
    });
    if (!pageReplaceActive) {
      return;
    }
    if (!result || !result.ok || !Array.isArray(result.items)) {
      return;
    }
    pending.forEach((item, index) => {
      const translated = NormalizePageText((result.items[packed.indexes[index]] || {}).translatedText || "");
      if (!translated || translated === item.text) {
        return;
      }
      pageReplaceForward.set(item.text, translated);
      pageReplaceBackward.set(translated, item.text);
      RememberOriginal(item.node, item.raw);
    });
    ApplyPageTranslations();
    ShowPageStatus("已替换当前可见文字，共 " + CountReplacedNodes() + " 处。");
  } catch (error) {
    ShowPageStatus("新出现的网页文字没有替换完成，你可以稍后再试。");
  } finally {
    pageReplaceScanBusy = false;
    if (pageReplaceScanAgain && pageReplaceActive) {
      pageReplaceScanAgain = false;
      SchedulePageReplaceScan();
    }
  }
}

function StartPageReplaceObserver() {
  if (!document.body) {
    return;
  }
  if (!pageReplaceObserver) {
    pageReplaceObserver = new MutationObserver(() => {
      if (!pageReplaceActive || pageReplaceApplying) {
        return;
      }
      ApplyPageTranslations();
      SchedulePageReplaceScan();
    });
    pageReplaceObserver.observe(document.body, {
      childList: true,
      subtree: true,
      characterData: true,
    });
  }
  window.addEventListener("scroll", OnPageReplaceScroll, { passive: true });
}

function StopPageReplaceObserver() {
  if (pageReplaceObserver) {
    pageReplaceObserver.disconnect();
    pageReplaceObserver = null;
  }
  window.removeEventListener("scroll", OnPageReplaceScroll);
  if (pageReplaceTimer) {
    clearTimeout(pageReplaceTimer);
    pageReplaceTimer = 0;
  }
  pageReplaceScanAgain = false;
}

function UniqueTexts(texts) {
  const unique = [];
  const indexes = texts.map((text) => {
    const found = unique.indexOf(text);
    if (found >= 0) {
      return found;
    }
    unique.push(text);
    return unique.length - 1;
  });
  return { unique, indexes };
}

async function ReplacePageText() {
  if (pageTextBusy) {
    return { ok: false, notice: "网页文字正在替换，请稍等。" };
  }
  pageTextBusy = true;
  try {
    RestorePageText();
    const nodes = CollectVisibleTextNodes();
    if (nodes.length === 0) {
      ShowPageStatus("当前可见区域没有可替换文字。");
      return { ok: false, notice: "当前可见区域没有可替换文字。" };
    }
    const texts = nodes.map((node) => NormalizePageText(node.nodeValue));
    const packed = UniqueTexts(texts);
    ShowPageStatus("正在替换网页文字...");
    const result = await chrome.runtime.sendMessage({
      type: "TranslateBatch",
      texts: packed.unique,
      sourceLang: "auto",
    });
    if (!result || !result.ok || !Array.isArray(result.items)) {
      ShowPageStatus((result && result.notice) || "网页文字替换没有完成。");
      return { ok: false, notice: (result && result.notice) || "网页文字替换没有完成。" };
    }
    pageTextOriginals = [];
    pageReplaceSeen = new WeakSet();
    pageReplaceForward = new Map();
    pageReplaceBackward = new Map();
    texts.forEach((source, index) => {
      const item = result.items[packed.indexes[index]] || {};
      const translated = NormalizePageText(item.translatedText || "");
      if (!translated || translated === source) {
        return;
      }
      pageReplaceForward.set(source, translated);
      pageReplaceBackward.set(translated, source);
    });
    if (pageReplaceForward.size === 0) {
      ShowPageStatus("译文和原文相同，页面文字没有换成新的内容。");
      return { ok: false, notice: "译文和原文相同，页面文字没有换成新的内容。" };
    }
    nodes.forEach((node) => RememberOriginal(node, node.nodeValue));
    pageReplaceActive = true;
    ApplyPageTranslations();
    StartPageReplaceObserver();
    await new Promise((resolve) => setTimeout(resolve, 360));
    ApplyPageTranslations();
    const changed = CountReplacedNodes();
    if (changed === 0) {
      pageReplaceActive = false;
      StopPageReplaceObserver();
      ShowPageStatus("页面文字没有换成译文，请再试一次。");
      return { ok: false, notice: "页面文字没有换成译文，请再试一次。" };
    }
    const notice = "已替换当前可见文字，共 " + changed + " 处。页面更新后会继续替换新出现的文字。";
    ShowPageStatus(notice);
    return { ok: true, count: changed, notice };
  } catch (error) {
    ShowPageStatus("网页文字替换没有完成，你可以稍后重试。");
    return { ok: false, notice: "网页文字替换没有完成，你可以稍后重试。" };
  } finally {
    pageTextBusy = false;
    if (pageReplaceScanAgain && pageReplaceActive) {
      pageReplaceScanAgain = false;
      SchedulePageReplaceScan();
    }
  }
}

function RestorePageText() {
  pageReplaceActive = false;
  StopPageReplaceObserver();
  pageReplaceApplying = true;
  try {
    pageTextOriginals.forEach((item) => {
      if (item.node && item.node.isConnected) {
        item.node.nodeValue = item.text;
      }
    });
    if (pageReplaceBackward.size > 0) {
      CollectVisibleTextNodes().forEach((node) => {
        const current = NormalizePageText(node.nodeValue);
        const original = pageReplaceBackward.get(current);
        if (original) {
          WriteNodeText(node, original);
        }
      });
    }
  } finally {
    pageReplaceApplying = false;
  }
  pageTextOriginals = [];
  pageReplaceSeen = new WeakSet();
  pageReplaceForward = new Map();
  pageReplaceBackward = new Map();
  const status = document.getElementById("livesub-page-status");
  if (status) {
    status.remove();
  }
}
