$ErrorActionPreference = "Stop"
python -m pip install rapidocr argostranslate pillow
python -c "import argostranslate.package; argostranslate.package.update_package_index(); pkgs=argostranslate.package.get_available_packages(); wanted={('ja','en'),('en','zh'),('zh','en'),('en','ja'),('ja','zh'),('zh','ja')};
[argostranslate.package.install_from_path(p.download()) for p in pkgs if (p.from_code, p.to_code) in wanted]"
Write-Output "宽松模式依赖已安装。Open mode dependencies are installed."
