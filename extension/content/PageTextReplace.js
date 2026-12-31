let pageTextOriginals = [];
let pageTextBusy = false;

function IsLiveSubNode(node) {
  const parent = node && node.parentElement;
  if (!parent) {
    return true;
  }
  return !!parent.closest("#livesub-subtitle-layer, #livesub-toggle-btn, .livesub-manga-cover, #livesub-page-status");
}

function CollectVisibleTextNodes() {
  const nodes = [];
  const walker = document.createTreeWalker(document.body, NodeFilter.SHOW_TEXT);
  while (walker.nextNode()) {
    const node = walker.currentNode;
    const text = (node.nodeValue || "").replace(/\s+/g, " ").trim();
    if (!text || text.length < 2) {
      continue;
    }
    if (IsLiveSubNode(node)) {
      continue;
    }
    const parent = node.parentElement;
    if (!parent) {
      continue;
    }
    const tag = parent.tagName;
    if (tag === "SCRIPT" || tag === "STYLE" || tag === "NOSCRIPT" || tag === "TEXTAREA" || tag === "INPUT") {
      continue;
    }
    const rect = parent.getBoundingClientRect();
    if (rect.width === 0 || rect.height === 0 || rect.bottom < 0 || rect.top > window.innerHeight) {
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
    document.documentElement.appendChild(status);
  }
  status.textContent = text;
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
    const texts = nodes.map((node) => (node.nodeValue || "").replace(/\s+/g, " ").trim());
    ShowPageStatus("正在替换网页文字...");
    const result = await chrome.runtime.sendMessage({
      type: "TranslateBatch",
      texts,
      sourceLang: "auto",
    });
    if (!result || !result.ok || !Array.isArray(result.items)) {
      ShowPageStatus((result && result.notice) || "网页文字替换没有完成。");
      return { ok: false, notice: (result && result.notice) || "网页文字替换没有完成。" };
    }
    pageTextOriginals = [];
    nodes.forEach((node, index) => {
      const item = result.items[index] || {};
      pageTextOriginals.push({ node, text: node.nodeValue });
      const translated = item.translatedText || item.sourceText || texts[index];
      node.nodeValue = translated;
    });
    ShowPageStatus("已替换当前可见文字，共 " + nodes.length + " 处。");
    return { ok: true, count: nodes.length };
  } catch (error) {
    ShowPageStatus("网页文字替换没有完成，你可以稍后重试。");
    return { ok: false, notice: "网页文字替换没有完成，你可以稍后重试。" };
  } finally {
    pageTextBusy = false;
  }
}

function RestorePageText() {
  pageTextOriginals.forEach((item) => {
    if (item.node) {
      item.node.nodeValue = item.text;
    }
  });
  pageTextOriginals = [];
  const status = document.getElementById("livesub-page-status");
  if (status) {
    status.remove();
  }
}
