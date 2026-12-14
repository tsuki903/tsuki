# -*- coding: utf-8 -*-
"""
把工程里的全部头文件与源文件合并生成一份可浏览的 HTML 代码册。
用法：在工程根目录执行  python tools/make_codebook.py
输出：LibrarySystem-全部代码.html
"""
import html
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "LibrarySystem-全部代码.html")

GROUPS = [
    ("公共工具层", "日期、输入校验、字符串、ISBN 校验", [
        "include/library/Common.h",
        "src/library/Common.cpp",
    ]),
    ("资源模型 book", "Resource 抽象基类 + 三个派生类", [
        "include/book/Resource.h",
        "src/book/Resource.cpp",
        "include/book/Book.h",
        "src/book/Book.cpp",
        "include/book/Magazine.h",
        "src/book/Magazine.cpp",
        "include/book/EBook.h",
        "src/book/EBook.cpp",
    ]),
    ("借阅人模型 reader", "Reader 抽象基类 + 两个派生类 + 借阅流水", [
        "include/reader/Reader.h",
        "src/reader/Reader.cpp",
        "include/reader/Student.h",
        "src/reader/Student.cpp",
        "include/reader/Teacher.h",
        "src/reader/Teacher.cpp",
        "include/reader/BorrowRecord.h",
        "src/reader/BorrowRecord.cpp",
    ]),
    ("业务层 library", "借还业务、馆藏与借阅人管理、持久化", [
        "include/library/Library.h",
        "src/library/Library.cpp",
    ]),
    ("界面层 library", "菜单、登录、输入输出", [
        "include/library/ConsoleApp.h",
        "src/library/ConsoleApp.cpp",
    ]),
    ("程序入口", "只创建对象并启动", [
        "src/main.cpp",
    ]),
]

KEYWORDS = (
    "alignas|alignof|auto|bool|break|case|catch|char|class|const|constexpr|continue|"
    "default|delete|do|double|else|enum|explicit|export|extern|false|float|for|friend|"
    "goto|if|inline|int|long|mutable|namespace|new|noexcept|nullptr|operator|override|"
    "private|protected|public|register|return|short|signed|sizeof|static|struct|switch|"
    "template|this|throw|true|try|typedef|typename|union|unsigned|using|virtual|void|"
    "volatile|while|final"
)

TOKEN = re.compile(
    r'(?P<comment>//[^\n]*|/\*[\s\S]*?\*/)'
    r'|(?P<str>"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\')'
    r'|(?P<pre>#\w+)'
    r'|(?P<kw>\b(?:' + KEYWORDS + r')\b)'
    r'|(?P<num>\b\d+(?:\.\d+)?[fFuUlL]*\b)'
)


def highlight(code):
    """先做 HTML 转义，再按 token 着色。"""
    text = html.escape(code, quote=False)

    def repl(m):
        kind = m.lastgroup
        return '<span class="%s">%s</span>' % (kind, m.group(0))

    return TOKEN.sub(repl, text)


def build():
    sections = []
    nav = []
    total_lines = 0
    file_count = 0

    for gi, (gname, gdesc, files) in enumerate(GROUPS):
        gid = "g%d" % gi
        nav.append('<div class="nav-g"><a class="nav-gh" href="#%s">%s</a>' % (gid, gname))
        nav.append('<div class="nav-gd">%s</div>' % gdesc)
        body = []

        for rel in files:
            path = os.path.join(ROOT, rel.replace("/", os.sep))
            if not os.path.exists(path):
                continue
            with open(path, "r", encoding="utf-8-sig", errors="replace") as f:
                src = f.read()
            src = src.replace("\r\n", "\n").replace("\r", "\n")
            lines = src.split("\n")
            if lines and lines[-1] == "":
                lines.pop()
            n = len(lines)
            total_lines += n
            file_count += 1

            fid = rel.replace("/", "-").replace(".", "-")
            name = os.path.basename(rel)
            nav.append('<a class="nav-f" href="#%s">%s</a>' % (fid, name))

            code_html = "\n".join(
                '<div class="line">%s</div>' % (highlight(l) if l.strip() else "&nbsp;")
                for l in lines
            )
            body.append(
                '<section id="%s" class="file">'
                '<div class="fhead"><span class="fpath">%s</span>'
                '<span class="fmeta">%d 行</span></div>'
                '<div class="code">%s</div></section>' % (fid, rel, n, code_html)
            )

        nav.append("</div>")
        sections.append(
            '<h2 id="%s" class="gt">%s<span class="gd">%s</span></h2>%s'
            % (gid, gname, gdesc, "".join(body))
        )

    style = """
*{box-sizing:border-box}
body{margin:0;font-family:"Segoe UI","Microsoft YaHei",system-ui,sans-serif;
     color:#2C2C2A;background:#FBFAF7}
.wrap{display:flex;align-items:flex-start}
aside{width:268px;flex:0 0 268px;position:sticky;top:0;height:100vh;overflow:auto;
      border-right:1px solid rgba(0,0,0,.1);padding:22px 0 40px;background:#F5F3EE}
.brand{padding:0 20px 16px;border-bottom:1px solid rgba(0,0,0,.08);margin-bottom:14px}
.brand b{display:block;font-size:15px;font-weight:600}
.brand span{display:block;font-size:12px;color:#888780;margin-top:6px;line-height:1.6}
.nav-g{margin:14px 0 4px}
.nav-gh{display:block;padding:5px 20px;font-size:13px;font-weight:600;color:#185FA5;
        text-decoration:none}
.nav-gh:hover{background:#EDEAE3}
.nav-gd{padding:0 20px 6px;font-size:11px;color:#A5A29A;line-height:1.5}
.nav-f{display:block;padding:4px 20px 4px 34px;font-size:12.5px;color:#5F5E5A;
       text-decoration:none;border-left:2px solid transparent}
.nav-f:hover{background:#EDEAE3;color:#2C2C2A;border-left-color:#378ADD}
main{flex:1;min-width:0;padding:34px 40px 120px;max-width:1180px}
h1{font-size:22px;font-weight:600;margin:0 0 10px}
.sub{font-size:13px;color:#5F5E5A;line-height:1.8;margin-bottom:8px}
.chips{display:flex;gap:10px;flex-wrap:wrap;margin:18px 0 30px}
.chip{background:#fff;border:1px solid rgba(0,0,0,.1);border-radius:8px;
      padding:8px 14px;font-size:12.5px;color:#5F5E5A}
.chip b{color:#185FA5;font-size:14px;font-weight:600;margin-right:4px}
h2.gt{font-size:16px;font-weight:600;margin:44px 0 18px;padding-bottom:9px;
      border-bottom:2px solid #185FA5}
.gd{font-size:12px;font-weight:400;color:#888780;margin-left:12px}
.file{margin:0 0 26px;border:1px solid rgba(0,0,0,.1);border-radius:10px;
      overflow:hidden;background:#fff}
.fhead{display:flex;justify-content:space-between;align-items:center;
       padding:9px 14px;background:#F5F3EE;border-bottom:1px solid rgba(0,0,0,.07)}
.fpath{font-family:Consolas,"Cascadia Mono",monospace;font-size:12.5px;color:#2C2C2A}
.fmeta{font-size:11.5px;color:#A5A29A}
.code{padding:12px 0;overflow-x:auto;counter-reset:ln;
      font-family:Consolas,"Cascadia Mono","Courier New",monospace;
      font-size:12.5px;line-height:1.62}
.line{display:block;white-space:pre;padding:0 16px 0 0}
.line::before{counter-increment:ln;content:counter(ln);display:inline-block;
              width:46px;text-align:right;margin-right:16px;color:#C9C6BD;
              user-select:none;-webkit-user-select:none}
.comment{color:#8C8A80;font-style:italic}
.str{color:#0F6E56}
.pre{color:#534AB7}
.kw{color:#185FA5;font-weight:600}
.num{color:#993C1D}
.back{position:fixed;right:26px;bottom:26px;background:#185FA5;color:#fff;
      text-decoration:none;font-size:12px;padding:9px 14px;border-radius:20px;
      opacity:.85}
@media print{aside,.back{display:none}main{max-width:none;padding:0}
  .file{break-inside:avoid;border:none}.code{font-size:10px}}
"""

    doc = """<!DOCTYPE html>
<html lang="zh-CN"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>图书馆借阅管理系统 · 全部代码</title>
<style>%s</style></head><body>
<div class="wrap">
<aside>
  <div class="brand"><b>图书馆借阅管理系统</b>
    <span>C++ 面向对象程序设计<br>全部源码 · 按层组织</span></div>
  %s
</aside>
<main>
  <h1>全部代码</h1>
  <div class="sub">按“数据流”顺序排列：工具层 → 模型层 → 业务层 → 界面层 → 入口。
  同一模块的头文件与源文件相邻，便于对照声明与实现。</div>
  <div class="chips">
    <div class="chip"><b>%d</b>个文件</div>
    <div class="chip"><b>%d</b>行代码</div>
    <div class="chip"><b>11</b>个类</div>
    <div class="chip"><b>7</b>个纯虚函数</div>
  </div>
  %s
</main></div>
<a class="back" href="#">回到顶部</a>
</body></html>""" % (style, "".join(nav), file_count, total_lines, "".join(sections))

    with open(OUT, "w", encoding="utf-8") as f:
        f.write(doc)
    return OUT, file_count, total_lines


if __name__ == "__main__":
    p, c, n = build()
    print("输出: %s" % p)
    print("文件: %d 个，共 %d 行" % (c, n))
    print("大小: %.0f KB" % (os.path.getsize(p) / 1024.0))
