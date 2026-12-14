# -*- coding: utf-8 -*-
"""生成图书馆借阅管理系统的类图（SVG + PlantUML 源码）。

布局与连线全部由本脚本计算，并做类框重叠自检，避免手工排版出错。
"""
import math
import os

OUT_DIR = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
W, H = 1340, 1030

FONT = "'Consolas','Microsoft YaHei',monospace"
C_BG = "#FFFFFF"
C_BOX = "#F7F9FC"
C_ABS = "#FFF6EA"
C_HEAD = "#E4ECF7"
C_HEAD_ABS = "#FFE3C2"
C_BORDER = "#3B5472"
C_TEXT = "#1E2A38"
C_SUB = "#69788A"
C_LINE = "#33475B"

LINE_H = 18
HEAD_H = 34
STEREO_H = 16
PAD = 14


def text_w(s, size=12.5):
    w = 0.0
    for ch in s:
        w += size * (1.0 if ord(ch) > 0x2E80 else 0.55)
    return w


class Box(object):
    def __init__(self, name, cn, abstract, attrs, ops, x, y):
        self.name, self.cn, self.abstract = name, cn, abstract
        self.attrs, self.ops, self.x, self.y = attrs, ops, x, y
        body = attrs + ops
        self.w = max(text_w(name, 15) + 36, text_w(cn, 11.5) + 36,
                     max([text_w(t) for t in body] or [0]) + 2 * PAD, 190)
        self.h = STEREO_H + HEAD_H + len(attrs) * LINE_H + 8 + len(ops) * LINE_H + 8
        self.x2, self.y2 = x + self.w, y + self.h

    def top(self, f=0.5):
        return (self.x + self.w * f, self.y)

    def bottom(self, f=0.5):
        return (self.x + self.w * f, self.y2)

    def left(self, f=0.5):
        return (self.x, self.y + self.h * f)

    def right(self, f=0.5):
        return (self.x2, self.y + self.h * f)


def esc(s):
    return s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")


def dia_v(x, y, size=9):
    """竖直方向的实心菱形，用于组合关系（菱形紧贴整体类一侧）。"""
    pts = [(0, -size * 1.55), (size * 0.62, 0), (0, size * 1.55), (-size * 0.62, 0)]
    p = " ".join("%.1f,%.1f" % (x + a, y + b) for a, b in pts)
    return ('<polygon points="%s" fill="%s" stroke="%s" stroke-width="1.3"/>'
            % (p, C_LINE, C_LINE))


def tri_up(x, y, size=10):
    pts = "%.1f,%.1f %.1f,%.1f %.1f,%.1f" % (x, y, x - size * 0.62, y + size,
                                              x + size * 0.62, y + size)
    return ('<polygon points="%s" fill="#FFFFFF" stroke="%s" stroke-width="1.3"/>'
            % (pts, C_LINE))


def arrow(x, y, deg, size=9):
    a = math.radians(deg)
    p2 = (x - size * math.cos(a - 0.42), y - size * math.sin(a - 0.42))
    p3 = (x - size * math.cos(a + 0.42), y - size * math.sin(a + 0.42))
    return ('<polygon points="%.1f,%.1f %.1f,%.1f %.1f,%.1f" fill="%s"/>'
            % (x, y, p2[0], p2[1], p3[0], p3[1], C_LINE))


def label(x, y, txt, anchor="middle", size=11, color=C_SUB):
    return ('<text x="%.1f" y="%.1f" font-size="%d" fill="%s" text-anchor="%s">%s</text>'
            % (x, y, size, color, anchor, esc(txt)))


def build():
    B = {}
    B['ConsoleApp'] = Box(
        "ConsoleApp", "界面层", False,
        ["-lib : Library", "-current : Reader*"],
        ["+run()", "-adminLoop()", "-readerLoop(Reader*)",
         "-borrowFlow()", "-returnFlow()"],
        40, 40)
    B['Library'] = Box(
        "Library", "图书馆 整体类", False,
        ["-resources : vector<Resource*>", "-readers : vector<Reader*>",
         "-records : vector<BorrowRecord>", "-dataDir : string"],
        ["+borrowBook(id, isbn) : bool", "+returnBook(id, isbn) : bool",
         "+addResource(Resource*) : bool", "+removeResource(isbn) : bool",
         "+addReader(Reader*) : bool", "+loadAll() : bool",
         "+saveResources() : void"],
        470, 40)
    B['Resource'] = Box(
        "Resource", "抽象基类 馆藏资源", True,
        ["#isbn, title, publisher : string", "#price : double",
         "#total, available : int", "#intro : char*  (三法则)"],
        ["+canBorrow() : bool   {virtual}",
         "+takeOne() / giveOne()   {virtual}",
         "+hasDueDate() : bool   {virtual}",
         "+typeName() : string   {纯虚}",
         "+showInfo(os)   {纯虚}",
         "+serialize() : string   {纯虚}",
         "+{static} fromLine(line) : Resource*"],
        110, 360)
    B['BorrowRecord'] = Box(
        "BorrowRecord", "借阅流水 值对象", False,
        ["-isbn, readerId : string", "-borrowDate, dueDate : Date",
         "-returnDate : Date", "-returned, dueDateValid : bool"],
        ["+isOverdue(today) : bool", "+overdueDays(today) : int",
         "+markReturned(d : Date)", "+serialize() : string"],
        470, 360)
    B['Reader'] = Box(
        "Reader", "抽象基类 借阅人", True,
        ["#id, name, dept : string", "#password : string",
         "#borrowed : vector<string>"],
        ["+borrow(Resource&, Date, BorrowRecord&) : BorrowResult",
         "+giveBack(Resource&) : bool", "+isFull() : bool",
         "+remainingQuota() : int", "+maxBorrow() : int   {纯虚}",
         "+borrowDays() : int   {纯虚}",
         "+typeName() : string   {纯虚}"],
        880, 360)
    B['Book'] = Box(
        "Book", "一般图书", False,
        ["-author : string", "-pages : int"],
        ["+showInfo(os)", "+serialize() : string"],
        40, 760)
    B['Magazine'] = Box(
        "Magazine", "杂志", False,
        ["-issue : string", "-cycle : string"],
        ["+showInfo(os)", "+serialize() : string"],
        300, 760)
    B['EBook'] = Box(
        "EBook", "电子资源", False,
        ["-format : string", "-sizeMb : double"],
        ["+canBorrow() -> 恒真", "+takeOne()/giveOne() 空实现",
         "+hasDueDate() -> false"],
        560, 760)
    B['Student'] = Box(
        "Student", "学生", False,
        ["-major : string"],
        ["+maxBorrow() = 5", "+borrowDays() = 30"],
        860, 760)
    B['Teacher'] = Box(
        "Teacher", "教师", False,
        ["-title : string"],
        ["+maxBorrow() = 10", "+borrowDays() = 60"],
        1090, 760)

    boxes = list(B.values())
    for i in range(len(boxes)):
        for j in range(i + 1, len(boxes)):
            a, b = boxes[i], boxes[j]
            if a.x < b.x2 and b.x < a.x2 and a.y < b.y2 and b.y < a.y2:
                raise SystemExit("类框重叠: %s / %s" % (a.name, b.name))
    if max(b.x2 for b in boxes) > W - 20:
        raise SystemExit("类框超出画布宽度")

    rel = []

    # 1) ConsoleApp ..> Library
    ca, lb = B['ConsoleApp'], B['Library']
    y = ca.y + ca.h * 0.62
    rel.append('<line x1="%.1f" y1="%.1f" x2="%.1f" y2="%.1f" stroke="%s" '
               'stroke-width="1.2" stroke-dasharray="6 4"/>'
               % (ca.x2, y, lb.x - 12, y, C_LINE))
    rel.append(arrow(lb.x - 1, y, 0))
    rel.append(label((ca.x2 + lb.x) / 2, y - 7, "调用业务接口"))

    # 2) Library *-- Resource / BorrowRecord / Reader（组合，菱形在整体类一侧）
    lib = B['Library']
    for name, frac, off in (('Resource', 0.32, 20), ('BorrowRecord', 0.5, 0), ('Reader', 0.74, -20)):
        dst = B[name]
        sx = lib.x + lib.w * frac + off
        tx, ty = dst.top(0.5)
        mid = (lib.y2 + dst.y) / 2
        rel.append('<path d="M%.1f %.1f V%.1f H%.1f V%.1f" fill="none" stroke="%s" '
                   'stroke-width="1.2"/>' % (sx, lib.y2, mid, tx, ty, C_LINE))
        rel.append(dia_v(sx, lib.y2 + 16))
        rel.append(label(sx + 12, lib.y2 + 20, "1", "start"))
        rel.append(label(tx + 10, ty - 8, "1..n", "start"))

    # 3) Resource <|-- Book / Magazine / EBook
    res = B['Resource']
    rbx, rby = res.bottom(0.5)
    for name in ('Book', 'Magazine', 'EBook'):
        d = B[name]
        tx, ty = d.top(0.5)
        rel.append('<path d="M%.1f %.1f L%.1f %.1f" fill="none" stroke="%s" '
                   'stroke-width="1.2"/>' % (rbx, rby, tx, ty - 10, C_LINE))
        rel.append(tri_up(tx, ty - 10))

    # 4) Reader <|-- Student / Teacher
    rd = B['Reader']
    rdx, rdy = rd.bottom(0.5)
    for name in ('Student', 'Teacher'):
        d = B[name]
        tx, ty = d.top(0.5)
        rel.append('<path d="M%.1f %.1f L%.1f %.1f" fill="none" stroke="%s" '
                   'stroke-width="1.2"/>' % (rdx, rdy, tx, ty - 10, C_LINE))
        rel.append(tri_up(tx, ty - 10))

    # 5) Reader ..> Resource（依赖：borrow 形参是 Resource&）
    p0 = rd.left(0.28)
    p2 = res.right(0.74)
    cx, cy = (p0[0] + p2[0]) / 2, 742
    rel.append('<path d="M%.1f %.1f Q%.1f %.1f %.1f %.1f" fill="none" stroke="%s" '
               'stroke-width="1.2" stroke-dasharray="6 4"/>'
               % (p0[0], p0[1], cx, cy, p2[0] + 11, p2[1], C_LINE))
    rel.append(arrow(p2[0] + 1, p2[1], 180))
    rel.append(label(cx, cy - 28, "依赖：borrow(Resource&) / giveBack(Resource&)"))

    # 6) Reader ..> BorrowRecord（生成借阅流水）
    br = B['BorrowRecord']
    y = br.y + br.h * 0.24
    rel.append('<line x1="%.1f" y1="%.1f" x2="%.1f" y2="%.1f" stroke="%s" '
               'stroke-width="1.2" stroke-dasharray="6 4"/>'
               % (rd.x - 12, y, br.x2, y, C_LINE))
    rel.append(arrow(br.x2 + 1, y, 180))
    rel.append(label((rd.x + br.x2) / 2, y - 7, "生成借阅记录"))

    # 7) 图例
    lx, ly = 44, 946
    rel.append('<rect x="%.1f" y="%.1f" width="620" height="72" rx="6" fill="#FAFBFD" '
               'stroke="#C9D5E3" stroke-width="1"/>' % (lx - 8, ly - 18))
    rel.append('<polygon points="%.1f,%.1f %.1f,%.1f %.1f,%.1f %.1f,%.1f" fill="%s"/>'
               % (lx + 4, ly - 4, lx + 12, ly - 10, lx + 20, ly - 4, lx + 12, ly + 2, C_LINE))
    rel.append(label(lx + 26, ly, "组合：Library 内的三个容器随整体对象创建/销毁", "start"))
    rel.append('<polygon points="%.1f,%.1f %.1f,%.1f %.1f,%.1f" fill="#FFFFFF" stroke="%s" '
               'stroke-width="1.2"/>' % (lx + 12, ly + 10, lx + 4, ly + 20, lx + 20, ly + 20, C_LINE))
    rel.append(label(lx + 26, ly + 20, "继承：派生类 is-a 基类，基类指针可指向派生类对象", "start"))
    rel.append('<line x1="%.1f" y1="%.1f" x2="%.1f" y2="%.1f" stroke="%s" stroke-width="1.2" '
               'stroke-dasharray="6 4"/>' % (lx, ly + 34, lx + 24, ly + 34, C_LINE))
    rel.append('<polygon points="%.1f,%.1f %.1f,%.1f %.1f,%.1f" fill="%s"/>'
               % (lx + 24, ly + 34, lx + 17, ly + 31, lx + 17, ly + 37, C_LINE))
    rel.append(label(lx + 32, ly + 38, "依赖：形参用到另一个类的对象", "start"))
    rel.append(label(lx + 320, ly + 38, "斜体类名 = 抽象类（含纯虚函数）", "start"))

    # ---------------------------------------------------------------- SVG
    out = ['<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" '
           'viewBox="0 0 %d %d" font-family="%s">' % (W, H, W, H, FONT),
           '<rect width="100%%" height="100%%" fill="%s"/>' % C_BG,
           label(W / 2, 26, "图书馆借阅管理系统  类图（组合 · 依赖 · 继承 · 多态）", "middle", 15, "#233447")]
    out.extend(rel)

    for b in boxes:
        fill = C_ABS if b.abstract else C_BOX
        head = C_HEAD_ABS if b.abstract else C_HEAD
        out.append('<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" rx="8" ry="8" '
                   'fill="%s" stroke="%s" stroke-width="1.3"/>'
                   % (b.x, b.y, b.w, b.h, fill, C_BORDER))
        out.append('<path d="M%.1f %.1f h%.1f a8 8 0 0 1 8 8 v%.1f h%.1f z" fill="%s"/>'
                   % (b.x, b.y, b.w - 8, HEAD_H - 8, -(b.w), head))
        out.append('<line x1="%.1f" y1="%.1f" x2="%.1f" y2="%.1f" stroke="%s" stroke-width="1.1"/>'
                   % (b.x, b.y + STEREO_H + HEAD_H, b.x2, b.y + STEREO_H + HEAD_H, C_BORDER))
        out.append(label(b.x + b.w / 2, b.y + 13, "«%s»" % b.cn, "middle", 11, C_SUB))
        style = ' font-style="italic"' if b.abstract else ''
        out.append('<text x="%.1f" y="%.1f" font-size="15" font-weight="bold" fill="%s" '
                   'text-anchor="middle"%s>%s</text>'
                   % (b.x + b.w / 2, b.y + STEREO_H + 23, C_TEXT, style, esc(b.name)))

        ty = b.y + STEREO_H + HEAD_H + 17
        for a in b.attrs:
            out.append('<text x="%.1f" y="%.1f" font-size="12.5" fill="%s">%s</text>'
                       % (b.x + PAD, ty, C_TEXT, esc(a)))
            ty += LINE_H
        ty += 3
        out.append('<line x1="%.1f" y1="%.1f" x2="%.1f" y2="%.1f" stroke="%s" '
                   'stroke-width="0.8" stroke-dasharray="3 3"/>'
                   % (b.x + 6, ty - 11, b.x2 - 6, ty - 11, C_SUB))
        ty += 4
        for o in b.ops:
            out.append('<text x="%.1f" y="%.1f" font-size="12.5" fill="%s">%s</text>'
                       % (b.x + PAD, ty, C_TEXT, esc(o)))
            ty += LINE_H
    out.append('</svg>')

    svg_path = os.path.join(OUT_DIR, "LibrarySystem-ClassDiagram.svg")
    with open(svg_path, "w", encoding="utf-8") as f:
        f.write("\n".join(out))

    # ---------------------------------------------------------------- PlantUML
    puml = ["@startuml", "skinparam classAttributeIconSize 0", "skinparam shadowing false",
            "skinparam class {", "  BackgroundColor #F7F9FC", "  BorderColor #3B5472",
            "  ArrowColor #33475B", "}", ""]
    kinds = [('ConsoleApp', 'class'), ('Library', 'class'), ('Resource', 'abstract class'),
             ('BorrowRecord', 'class'), ('Reader', 'abstract class'), ('Book', 'class'),
             ('Magazine', 'class'), ('EBook', 'class'), ('Student', 'class'), ('Teacher', 'class')]
    for key, tag in kinds:
        b = B[key]
        puml.append('%s "%s" as %s {' % (tag, b.cn, key))
        for a in b.attrs:
            puml.append('  ' + a)
        puml.append('  --')
        for o in b.ops:
            puml.append('  ' + o)
        puml.append('}')
        puml.append('')
    puml += ['ConsoleApp ..> Library : 调用业务接口',
             'Library *-- "1..n" Resource : 组合',
             'Library *-- "1..n" Reader : 组合',
             'Library *-- "1..n" BorrowRecord : 组合',
             'Resource <|-- Book', 'Resource <|-- Magazine', 'Resource <|-- EBook',
             'Reader <|-- Student', 'Reader <|-- Teacher',
             'Reader ..> Resource : borrow(Resource&)', 'Reader ..> BorrowRecord : 生成记录',
             '@enduml']
    puml_path = os.path.join(OUT_DIR, "LibrarySystem-ClassDiagram.puml")
    with open(puml_path, "w", encoding="utf-8") as f:
        f.write("\n".join(puml))

    print("OK  SVG :", svg_path)
    print("OK  PUML:", puml_path)
    for b in boxes:
        print("    %-13s x %4.0f..%4.0f   y %4.0f..%4.0f" % (b.name, b.x, b.x2, b.y, b.y2))


if __name__ == "__main__":
    build()
