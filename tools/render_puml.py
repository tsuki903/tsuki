"""用 PlantUML 官方渲染服务把 .puml 导出为 PNG。

用法：python tools/render_puml.py <源文件.puml> <输出.png>
先请求 /txt/ 端点校验语法（返回错误信息时可读），再请求 /png/ 下载位图。
"""
import base64
import sys
import urllib.request
import zlib


def encode(text: str) -> str:
    data = zlib.compress(text.encode("utf-8"), 9)[2:-4]  # raw deflate
    alphabet = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz-_"
    out = []
    i = 0
    while i < len(data):
        b1 = data[i]
        b2 = data[i + 1] if i + 1 < len(data) else 0
        b3 = data[i + 2] if i + 2 < len(data) else 0
        out.append(alphabet[b1 >> 2])
        out.append(alphabet[((b1 & 0x03) << 4) | (b2 >> 4)])
        out.append(alphabet[((b2 & 0x0F) << 2) | (b3 >> 6)])
        out.append(alphabet[b3 & 0x3F])
        i += 3
    return "".join(out)


def fetch(url: str) -> bytes:
    req = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0"})
    with urllib.request.urlopen(req, timeout=60) as resp:
        return resp.read()


def main() -> int:
    src, dst = sys.argv[1], sys.argv[2]
    with open(src, "r", encoding="utf-8") as f:
        text = f.read()
    code = encode(text)

    check = fetch("https://www.plantuml.com/plantuml/txt/" + code).decode("utf-8", "replace")
    if "Syntax Error" in check or "Cannot find" in check:
        print("语法错误：\n" + check[:2000])
        return 2

    png = fetch("https://www.plantuml.com/plantuml/png/" + code)
    with open(dst, "wb") as f:
        f.write(png)
    print(f"OK {dst} {len(png)} bytes")
    return 0


if __name__ == "__main__":
    sys.exit(main())
