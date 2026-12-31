import json
import logging
import os
import sys
import zipfile
from io import BytesIO
from urllib.request import urlopen

from PIL import Image

logging.getLogger("RapidOCR").setLevel(logging.ERROR)

MODEL_URLS = {
    ("ja", "en"): "https://data.argosopentech.com/argospm/v1/translate-ja_en-1_1.argosmodel",
    ("en", "ja"): "https://data.argosopentech.com/argospm/v1/translate-en_ja-1_1.argosmodel",
    ("en", "zh"): "https://data.argosopentech.com/argospm/v1/translate-en_zh-1_9.argosmodel",
    ("zh", "en"): "https://data.argosopentech.com/argospm/v1/translate-zh_en-1_9.argosmodel",
}

OCR_CACHE = {}
TRANSLATOR_CACHE = {}
TOKENIZER_CACHE = {}
DICT_CACHE = None
PACKAGE_INDEX = None


def WriteJson(payload):
    text = json.dumps(payload, ensure_ascii=False)
    sys.stdout.buffer.write(text.encode("utf-8"))
    sys.stdout.buffer.write(b"\n")
    sys.stdout.buffer.flush()


def NormalizeLang(code):
    if code in ("zh", "zh-cn", "zh-CN", "zh-tw", "zh-TW"):
        return "zh"
    if code in ("ja", "jp"):
        return "ja"
    if code in ("en",):
        return "en"
    return "auto" if code in ("", "auto", None) else code


def DetectLang(text):
    kana = 0
    cjk = 0
    latin = 0
    for char in text:
        code = ord(char)
        if 0x3040 <= code <= 0x30FF:
            kana += 1
        elif 0x4E00 <= code <= 0x9FFF:
            cjk += 1
        elif char.isalpha():
            latin += 1
    if kana > 0:
        return "ja"
    if cjk > 0:
        return "zh"
    if latin > 0:
        return "en"
    return "zh"


def AppDataDir():
    configured = os.environ.get("LIVESUB_MODEL_DIR", "").strip()
    if configured:
        return configured
    appData = os.environ.get("APPDATA", "")
    if appData:
        return os.path.join(appData, "LiveSub", "models")
    return os.path.join(os.path.expanduser("~"), ".livesub", "models")


def CandidateModelRoots():
    roots = [AppDataDir()]
    localShare = os.path.join(os.path.expanduser("~"), ".local", "share", "argos-translate", "packages")
    roots.append(localShare)
    return roots


def ReadMetadata(packageDir):
    metadataPath = os.path.join(packageDir, "metadata.json")
    if not os.path.isfile(metadataPath):
        return None
    with open(metadataPath, encoding="utf-8") as handle:
        return json.load(handle)


def BuildPackageIndex():
    global PACKAGE_INDEX
    if PACKAGE_INDEX is not None:
        return PACKAGE_INDEX
    index = {}
    for root in CandidateModelRoots():
        if not os.path.isdir(root):
            continue
        for name in os.listdir(root):
            packageDir = os.path.join(root, name)
            metadata = ReadMetadata(packageDir)
            if not metadata:
                continue
            source = NormalizeLang(metadata.get("from_code", ""))
            target = NormalizeLang(metadata.get("to_code", ""))
            modelDir = os.path.join(packageDir, "model")
            sentencePiece = os.path.join(packageDir, "sentencepiece.model")
            if source and target and os.path.isdir(modelDir) and os.path.isfile(sentencePiece):
                index[(source, target)] = packageDir
    PACKAGE_INDEX = index
    return index


def ExtractModel(archiveBytes, source, target):
    outputDir = os.path.join(AppDataDir(), source + "_" + target)
    os.makedirs(outputDir, exist_ok=True)
    with zipfile.ZipFile(BytesIO(archiveBytes)) as archive:
        for item in archive.infolist():
            name = item.filename.replace("\\", "/")
            parts = [part for part in name.split("/") if part]
            if not parts or "stanza" in parts or "minisbd" in parts or "spacy" in parts:
                continue
            relative = "/".join(parts[1:] if len(parts) > 1 else parts)
            if not relative or relative.endswith("/"):
                continue
            targetPath = os.path.join(outputDir, relative.replace("/", os.sep))
            os.makedirs(os.path.dirname(targetPath), exist_ok=True)
            with archive.open(item) as sourceFile, open(targetPath, "wb") as targetFile:
                targetFile.write(sourceFile.read())
    global PACKAGE_INDEX
    PACKAGE_INDEX = None
    return outputDir


def EnsurePackage(source, target):
    index = BuildPackageIndex()
    if (source, target) in index:
        return index[(source, target)]
    url = MODEL_URLS.get((source, target))
    if not url:
        raise RuntimeError("当前没有 " + source + " 到 " + target + " 的轻量翻译模型。")
    with urlopen(url, timeout=60) as response:
        archiveBytes = response.read()
    return ExtractModel(archiveBytes, source, target)


def LoadTranslator(source, target):
    key = (source, target)
    if key in TRANSLATOR_CACHE:
        return TRANSLATOR_CACHE[key], TOKENIZER_CACHE[key]
    import ctranslate2
    import sentencepiece as spm

    packageDir = EnsurePackage(source, target)
    translator = ctranslate2.Translator(
        os.path.join(packageDir, "model"),
        device="cpu",
        compute_type="int8",
        inter_threads=1,
        intra_threads=2,
    )
    tokenizer = spm.SentencePieceProcessor(model_file=os.path.join(packageDir, "sentencepiece.model"))
    TRANSLATOR_CACHE[key] = translator
    TOKENIZER_CACHE[key] = tokenizer
    return translator, tokenizer


def CleanTranslated(text, targetLang):
    cleaned = (text or "").replace("▁", " ").strip()
    if targetLang == "zh":
        cleaned = cleaned.replace(" ", "")
    return cleaned


def IsWeakTranslation(text):
    clean = (text or "").strip()
    if not clean:
        return True
    if clean.lower() in ("contact us", "contacts", "联系我们"):
        return True
    if "⁇" in clean:
        return True
    letters = sum(1 for char in clean if char.isalpha() or ("\u4e00" <= char <= "\u9fff"))
    return letters < 2


def TranslatePair(text, source, target):
    translator, tokenizer = LoadTranslator(source, target)
    tokens = tokenizer.encode(text, out_type=str)
    if not tokens:
        return text
    result = translator.translate_batch(
        [tokens],
        beam_size=4,
        max_batch_size=1,
        replace_unknowns=True,
        length_penalty=0.2,
    )
    decoded = tokenizer.decode_pieces(result[0].hypotheses[0])
    return CleanTranslated(decoded, target)


def TranslatePairStable(text, source, target):
    translated = TranslatePair(text, source, target)
    if source != "ja" or not IsWeakTranslation(translated):
        return translated
    variants = []
    stripped = text.rstrip("。！？!?．. ")
    if stripped and stripped != text:
        variants.append(stripped)
    if "？" in text or "?" in text:
        variants.append(text.replace("？", "。").replace("?", "."))
    for variant in variants:
        retry = TranslatePair(variant, source, target)
        if not IsWeakTranslation(retry):
            return retry
    return translated


def LoadDictionary():
    global DICT_CACHE
    if DICT_CACHE is not None:
        return DICT_CACHE
    dictPath = os.path.join(os.path.dirname(os.path.abspath(__file__)), "OpenModeDict.json")
    if not os.path.isfile(dictPath):
        DICT_CACHE = {}
        return DICT_CACHE
    with open(dictPath, encoding="utf-8") as handle:
        DICT_CACHE = json.load(handle)
    return DICT_CACHE


def LookupDictionary(text, sourceLang, targetLang):
    dictionary = LoadDictionary()
    sourceTable = dictionary.get(sourceLang, {})
    targetTable = sourceTable.get(targetLang, {})
    clean = (text or "").strip()
    if clean in targetTable:
        return targetTable[clean]
    compact = clean.replace(" ", "").replace("\n", "")
    if compact in targetTable:
        return targetTable[compact]
    return ""


def SplitSentences(text):
    pieces = []
    current = ""
    for char in text:
        current += char
        if char in "。！？!?":
            piece = current.strip()
            if piece:
                pieces.append(piece)
            current = ""
    tail = current.strip()
    if tail:
        pieces.append(tail)
    return pieces or [text]


def TranslateOne(text, source, target, useDict):
    if useDict:
        hit = LookupDictionary(text, source, target)
        if hit:
            return hit
    if (source, target) in MODEL_URLS or (source, target) in BuildPackageIndex():
        translated = TranslatePairStable(text, source, target)
    elif source != "en" and target != "en":
        middle = TranslatePairStable(text, source, "en")
        if useDict:
            hit = LookupDictionary(middle, "en", target)
            if hit:
                return hit
        translated = TranslatePair(middle, "en", target)
    else:
        raise RuntimeError("当前语言组合没有可用的轻量翻译路径。")
    if IsWeakTranslation(translated):
        return text
    return translated


def TranslateText(text, sourceLang, targetLang, useDict):
    source = NormalizeLang(sourceLang)
    target = NormalizeLang(targetLang)
    clean = (text or "").strip()
    if not clean:
        return ""
    if source == "auto":
        source = DetectLang(clean)
    if target == "auto":
        target = "zh"
    if source == target:
        return clean
    if useDict:
        hit = LookupDictionary(clean, source, target)
        if hit:
            return hit
    sentences = SplitSentences(clean)
    if len(sentences) == 1:
        return TranslateOne(sentences[0], source, target, useDict)
    translated = [TranslateOne(sentence, source, target, useDict) for sentence in sentences]
    joiner = "" if target == "zh" else " "
    return joiner.join(translated)


def GetOcrEngine(sourceLang):
    lang = "japan" if sourceLang in ("ja", "auto") else "default"
    if lang in OCR_CACHE:
        return OCR_CACHE[lang]
    from rapidocr import EngineType, ModelType, OCRVersion, RapidOCR

    if lang == "japan":
        engine = RapidOCR(
            params={
                "Global.use_cls": False,
                "Rec.engine_type": EngineType.ONNXRUNTIME,
                "Rec.lang_type": "japan",
                "Rec.model_type": ModelType.MOBILE,
                "Rec.ocr_version": OCRVersion.PPOCRV4,
            }
        )
    else:
        engine = RapidOCR(params={"Global.use_cls": False})
    OCR_CACHE[lang] = engine
    return engine


def MergeNearbyBlocks(blocks):
    if not blocks:
        return []
    ordered = sorted(blocks, key=lambda item: (item["y"], item["x"]))
    merged = [ordered[0]]
    for block in ordered[1:]:
        last = merged[-1]
        sameLine = abs((last["y"] + last["h"] / 2) - (block["y"] + block["h"] / 2)) < 0.06
        closeX = block["x"] <= last["x"] + last["w"] + 0.04
        closeY = block["y"] <= last["y"] + last["h"] + 0.03
        sameColumn = abs((last["x"] + last["w"] / 2) - (block["x"] + block["w"] / 2)) < 0.12
        if (sameLine and closeX) or (closeY and sameColumn):
            right = max(last["x"] + last["w"], block["x"] + block["w"])
            bottom = max(last["y"] + last["h"], block["y"] + block["h"])
            last["x"] = min(last["x"], block["x"])
            last["y"] = min(last["y"], block["y"])
            last["w"] = right - last["x"]
            last["h"] = bottom - last["y"]
            last["sourceText"] = last["sourceText"] + block["sourceText"]
        else:
            merged.append(block)
    return merged


def RunOcr(imagePath, sourceLang):
    image = Image.open(imagePath)
    width, height = image.size
    engine = GetOcrEngine(NormalizeLang(sourceLang))
    result = engine(imagePath)
    blocks = []
    txts = getattr(result, "txts", None) or []
    boxes = getattr(result, "boxes", None)
    if boxes is None:
        return blocks
    for index, text in enumerate(txts):
        clean = (text or "").strip()
        if not clean:
            continue
        box = boxes[index]
        xs = [float(point[0]) for point in box]
        ys = [float(point[1]) for point in box]
        blocks.append(
            {
                "x": max(0.0, min(xs) / width),
                "y": max(0.0, min(ys) / height),
                "w": max(0.01, (max(xs) - min(xs)) / width),
                "h": max(0.01, (max(ys) - min(ys)) / height),
                "sourceText": clean,
            }
        )
    return MergeNearbyBlocks(blocks)


def RunManga(payload):
    imagePath = payload.get("imagePath", "")
    sourceLang = payload.get("sourceLang", "auto")
    targetLang = payload.get("targetLang", "zh")
    useDict = bool(payload.get("useDict", True))
    blocks = RunOcr(imagePath, sourceLang)
    if not blocks:
        return {"ok": False, "error": "当前页没有识别到可翻译文字。", "blocks": []}
    for block in blocks:
        try:
            block["translatedText"] = TranslateText(block["sourceText"], sourceLang, targetLang, useDict)
        except Exception:
            block["translatedText"] = block["sourceText"]
    return {"ok": True, "blocks": blocks}


def RunTranslate(payload):
    text = payload.get("text", "")
    sourceLang = payload.get("sourceLang", "auto")
    targetLang = payload.get("targetLang", "zh")
    useDict = bool(payload.get("useDict", True))
    translated = TranslateText(text, sourceLang, targetLang, useDict)
    return {"ok": bool(translated), "text": translated or text}


def RunTranslateBatch(payload):
    texts = payload.get("texts") or []
    sourceLang = payload.get("sourceLang", "auto")
    targetLang = payload.get("targetLang", "zh")
    useDict = bool(payload.get("useDict", True))
    translated = []
    for text in texts:
        try:
            translated.append(TranslateText(text, sourceLang, targetLang, useDict) or text)
        except Exception:
            translated.append(text)
    return {"ok": True, "texts": translated}


def HandlePayload(payload):
    action = payload.get("action", "")
    if action == "manga":
        return RunManga(payload)
    if action == "translate":
        return RunTranslate(payload)
    if action == "translateBatch":
        return RunTranslateBatch(payload)
    if action == "ping":
        return {"ok": True, "ready": True}
    return {"ok": False, "error": "未知的宽松模式动作。"}


def RunOnce(requestPath):
    with open(requestPath, encoding="utf-8") as handle:
        payload = json.load(handle)
    try:
        result = HandlePayload(payload)
    except Exception as error:
        result = {"ok": False, "error": str(error), "blocks": []}
    WriteJson(result)
    return 0 if result.get("ok") else 1


def RunResident():
    WriteJson({"ok": True, "ready": True})
    while True:
        line = sys.stdin.buffer.readline()
        if not line:
            break
        text = line.decode("utf-8").strip()
        if not text:
            continue
        try:
            payload = json.loads(text)
            result = HandlePayload(payload)
        except Exception as error:
            result = {"ok": False, "error": str(error), "blocks": []}
        WriteJson(result)
    return 0


def SilenceStderr():
    try:
        appData = os.environ.get("APPDATA", "")
        logDir = os.path.join(appData, "LiveSub", "logs") if appData else os.path.join(os.path.expanduser("~"), ".livesub", "logs")
        os.makedirs(logDir, exist_ok=True)
        sys.stderr = open(os.path.join(logDir, "open-mode-worker.log"), "a", encoding="utf-8")
    except Exception:
        sys.stderr = open(os.devnull, "w", encoding="utf-8")


def main():
    SilenceStderr()
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
    if len(sys.argv) >= 3 and sys.argv[1] == "once":
        return RunOnce(sys.argv[2])
    return RunResident()


if __name__ == "__main__":
    sys.exit(main())
