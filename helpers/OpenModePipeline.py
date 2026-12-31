import json
import logging
import sys

import torch

original_load = torch.load


def LoadTorch(*args, **kwargs):
    kwargs["weights_only"] = False
    return original_load(*args, **kwargs)


torch.load = LoadTorch

from PIL import Image
from rapidocr import EngineType, ModelType, OCRVersion, RapidOCR
import argostranslate.package
import argostranslate.translate

logging.getLogger("RapidOCR").setLevel(logging.ERROR)


ENGINE_CACHE = {}


def NormalizeLang(code):
    if code in ("zh", "zh-cn", "zh-CN"):
        return "zh"
    if code in ("ja", "jp"):
        return "ja"
    if code in ("en",):
        return "en"
    return "en" if code == "auto" else code


def EnsureArgosPackages():
    installed = {(lang.code) for lang in argostranslate.translate.get_installed_languages()}
    needed = {"en", "zh", "ja"}
    if needed.issubset(installed):
        return
    argostranslate.package.update_package_index()
    wanted = {("ja", "en"), ("en", "zh"), ("zh", "en"), ("en", "ja"), ("ja", "zh"), ("zh", "ja")}
    for package in argostranslate.package.get_available_packages():
        if (package.from_code, package.to_code) in wanted:
            argostranslate.package.install_from_path(package.download())


def GetOcrEngine(sourceLang):
    lang = "japan" if sourceLang == "ja" else "auto"
    if lang in ENGINE_CACHE:
        return ENGINE_CACHE[lang]
    if sourceLang == "ja":
        engine = RapidOCR(
            params={
                "Rec.engine_type": EngineType.ONNXRUNTIME,
                "Rec.lang_type": "japan",
                "Rec.model_type": ModelType.MOBILE,
                "Rec.ocr_version": OCRVersion.PPOCRV4,
            }
        )
    else:
        engine = RapidOCR()
    ENGINE_CACHE[lang] = engine
    return engine


def RunOcr(imagePath, sourceLang):
    image = Image.open(imagePath)
    width, height = image.size
    engine = GetOcrEngine(sourceLang)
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


def MergeNearbyBlocks(blocks):
    if not blocks:
        return []
    ordered = sorted(blocks, key=lambda item: (item["y"], item["x"]))
    merged = [ordered[0]]
    for block in ordered[1:]:
        last = merged[-1]
        sameLine = abs((last["y"] + last["h"] / 2) - (block["y"] + block["h"] / 2)) < 0.06
        closeX = block["x"] <= last["x"] + last["w"] + 0.04
        if sameLine and closeX:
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


def TranslateText(text, sourceLang, targetLang):
    source = NormalizeLang(sourceLang)
    target = NormalizeLang(targetLang)
    if not text:
        return ""
    if source == target:
        return text
    EnsureArgosPackages()
    return argostranslate.translate.translate(text, source, target)


def RunManga(payload):
    imagePath = payload.get("imagePath", "")
    sourceLang = payload.get("sourceLang", "auto")
    targetLang = payload.get("targetLang", "zh")
    blocks = RunOcr(imagePath, sourceLang)
    if not blocks:
        return {"ok": False, "error": "当前页没有识别到可翻译文字。", "blocks": []}
    for block in blocks:
        try:
            block["translatedText"] = TranslateText(block["sourceText"], sourceLang, targetLang)
        except Exception:
            block["translatedText"] = block["sourceText"]
    return {"ok": True, "blocks": blocks}


def RunTranslate(payload):
    text = payload.get("text", "")
    sourceLang = payload.get("sourceLang", "auto")
    targetLang = payload.get("targetLang", "zh")
    translated = TranslateText(text, sourceLang, targetLang)
    return {"ok": bool(translated), "text": translated or text}


def WriteJson(payload):
    text = json.dumps(payload, ensure_ascii=False)
    sys.stdout.buffer.write(text.encode("utf-8"))
    sys.stdout.buffer.write(b"\n")
    sys.stdout.buffer.flush()


def main():
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
        sys.stderr.reconfigure(encoding="utf-8")
    if len(sys.argv) < 3 or sys.argv[1] != "run":
        WriteJson({"ok": False, "error": "宽松模式辅助脚本参数不正确。"})
        return 1
    with open(sys.argv[2], encoding="utf-8") as handle:
        payload = json.load(handle)
    action = payload.get("action", "")
    try:
        if action == "manga":
            result = RunManga(payload)
        elif action == "translate":
            result = RunTranslate(payload)
        else:
            result = {"ok": False, "error": "未知的宽松模式动作。"}
    except Exception as error:
        result = {"ok": False, "error": str(error), "blocks": []}
    WriteJson(result)
    return 0 if result.get("ok") else 1


if __name__ == "__main__":
    sys.exit(main())
