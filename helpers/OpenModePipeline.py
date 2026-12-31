import sys

from OpenModeWorker import RunOnce, WriteJson


def main():
    if len(sys.argv) < 3 or sys.argv[1] != "run":
        WriteJson({"ok": False, "error": "宽松模式辅助脚本参数不正确。"})
        return 1
    return RunOnce(sys.argv[2])


if __name__ == "__main__":
    sys.exit(main())
