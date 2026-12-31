using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Drawing.Text;
using System.Collections.Generic;

partial class Bay
{
    // A transparent Windows drawing surface supplies antialiased Chinese labels.
    // Only refresh it when necessary; the 3D scene renders independently.
    Bitmap panel;
    float lastUI = -1;
    Dictionary<int, Font> fonts = new Dictionary<int, Font>();
    static System.Drawing.Color C(int rgb, int alpha = 255)
    {
        return System.Drawing.Color.FromArgb(alpha, (rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255);
    }
    const int White = 0xfff9e9, Mint = 0x78f5dd, Amber = 0xffce73, Blue = 0x102439, Muted = 0xc7dce6;
    void Label(Graphics g, string str, float x, float y, int size, int color, bool bold = false, int align = 0)
    {
        int key = bold ? -size : size;
        if (!fonts.ContainsKey(key))
            fonts[key] = new Font("Microsoft YaHei UI", size, bold ? FontStyle.Bold : FontStyle.Regular,
                                  GraphicsUnit.Pixel);
        using (var brush = new SolidBrush(C(color))) using (var fmt = new StringFormat())
        {
            fmt.LineAlignment = StringAlignment.Center;
            fmt.Alignment = align == 0   ? StringAlignment.Near
                            : align == 1 ? StringAlignment.Center
                                         : StringAlignment.Far;
            g.DrawString(str, fonts[key], brush, new PointF(x, y), fmt);
        }
    }
    void Round(Graphics g, float x, float y, float w, float h, float radius, int color, int alpha = 215)
    {
        using (var path = new GraphicsPath()) using (var brush = new SolidBrush(C(color, alpha)))
        {
            float d = radius * 2;
            path.AddArc(x, y, d, d, 180, 90);
            path.AddArc(x + w - d, y, d, d, 270, 90);
            path.AddArc(x + w - d, y + h - d, d, d, 0, 90);
            path.AddArc(x, y + h - d, d, d, 90, 90);
            path.CloseFigure();
            g.FillPath(brush, path);
        }
    }
    void Dot(Graphics g, float x, float y, float r, int c, int a = 255)
    {
        using (var b = new SolidBrush(C(c, a))) g.FillEllipse(b, x - r, y - r, 2 * r, 2 * r);
    }
    void Line(Graphics g, float x, float y, float u, float v, float w, int c, int a = 255)
    {
        using (var pen = new Pen(C(c, a), w)) g.DrawLine(pen, x, y, u, v);
    }
    void Radar(Graphics g, float x, float y)
    {
        Dot(g, x, y, 80, Blue, 208);
        using (var pen = new Pen(C(White, 130), 1.4f)) g.DrawEllipse(pen, x - 76, y - 76, 152, 152);
        for (int i = 0; i < 36; i++)
        {
            float a = i * TAU / 36;
            float r = i % 3 == 0 ? 68 : 72;
            Line(g, x + r * Sin(a), y - r * Cos(a), x + 75 * Sin(a), y - 75 * Cos(a), 1, White, 113);
        }
        Label(g, "N", x, y - 68, 11, White, true, 1);
        // North-up plan, including the jetty and the current heading.
        Dot(g, x, y, 19, 0x528383);
        Dot(g, x, y, 15, 0x8cae86);
        Line(g, x + 3, y + 11, x + 3, y + 21, 3, 0xe2b079);
        Dot(g, x - 5, y - 2, 4, White);
        Dot(g, x - 5, y - 2, 2, 0xf35930);
        float px = x + (pos.x + 1) * 3.14f, py = y + pos.z * 3.14f;
        for (int i = 0; i < Route.Length; i++)
        {
            float tx = x + (Route[i].x + 1) * 3.14f, ty = y + Route[i].z * 3.14f;
            if (i == stage)
            {
                for (int j = 1; j < 10; j++)
                    Dot(g, Mix(tx, px, j * .1f), Mix(ty, py, j * .1f), 1, Amber, 209);
                Dot(g, tx, ty, 9 + 1.5f * Sin(time * 4), Amber, 73);
            }
            Dot(g, tx, ty, i == stage ? 5 : 3.5f, i == stage ? Amber : i < stage ? Mint : Muted);
            if (i > stage)
                Dot(g, tx, ty, 1.9f, Blue);
        }
        var save = g.Save();
        g.TranslateTransform(px, py);
        g.RotateTransform(yaw * DEG);
        var tri = new PointF[] { new PointF(0, -10), new PointF(6, 7), new PointF(0, 4), new PointF(-6, 7) };
        using (var pen = new Pen(C(Blue), 2.5f)) g.DrawPolygon(pen, tri);
        g.FillPolygon(Brushes.White, tri);
        g.Restore(save);
    }
    string ClockText() { return ((int)elapsed / 60).ToString("00") + ":" + ((int)elapsed % 60).ToString("00"); }
    void PaintHud(Graphics g, float w, float h)
    {
        g.SmoothingMode = SmoothingMode.AntiAlias;
        g.TextRenderingHint = TextRenderingHint.AntiAliasGridFit;
        Round(g, 24, 23, 252, 113, 16, Blue);
        Label(g, "暮湾航标", 41, 51, 25, White, true);
        Label(g, stage + " / 5", 257, 52, 20, finish ? Mint : Amber, true, 2);
        for (int i = 0; i < 5; i++)
            Round(g, 44 + i * 44, 78, 38, 5, 2.5f,
                  i < stage    ? Mint
                  : i == stage ? Amber
                               : Muted,
                  i <= stage ? 255 : 55);
        string msg = finish ? "航道已点亮 · 灯塔运行中"
                            : "驶入金色光圈   ·   " + (Route[stage] - pos).Len().ToString("0.0") + " m";
        Label(g, msg, 41, 107, 16, finish ? Mint : White);
        Radar(g, w - 105, 105);
        if (!finish)
        {
            V to = Route[stage] - pos;
            float turn = Wrap((float)Math.Atan2(to.x, -to.z) - yaw);
            string hint = Math.Abs(turn) < .19f ? "保持航向" : (turn > 0 ? "右转  D" : "左转  A");
            Round(g, w - 172, 193, 134, 34, 17, Blue);
            Label(g, auto ? "自动航行" : hint, w - 105, 209, 16, Amber, true, 1);
        }
        float y = h - 93;
        Round(g, 24, y, 214, 69, 14, Blue);
        Label(g, Math.Abs(speed).ToString("0.0"), 40, y + 25, 27, White, true);
        Label(g, "m/s", 99, y + 29, 14, Muted);
        Label(g, ClockText(), 219, y + 24, 18, Mint, true, 2);
        Label(g,
              (view == 0   ? "全景视角"
               : view == 1 ? "跟船视角"
                           : "船首视角") +
                  "   /   " + (auto ? "自动航行" : "手动驾驶"),
              40, y + 51, 13, Muted);
        string[] keys = { "W S", "A D", "C", "T", "N", "空格", "F1" };
        string[] actions = { "前进 / 后退", "转向", "视角", "自动", "昼夜", "暂停", "帮助" };
        float total = 0;
        for (int i = 0; i < 7; i++)
            total += (keys[i].Length > 1 ? 44 : 28) + actions[i].Length * 15 + 26;
        float left = w - 24 - total - 17;
        Round(g, left, h - 72, total + 17, 48, 14, Blue);
        left += 14;
        for (int i = 0; i < 7; i++)
        {
            float k = keys[i].Length > 1 ? 44 : 28;
            Round(g, left, h - 61, k, 26, 5, White, 38);
            Label(g, keys[i], left + k / 2, h - 49, 14, White, true, 1);
            Label(g, actions[i], left + k + 6, h - 49, 14, Muted);
            left += k + actions[i].Length * 15 + 26;
        }
        if (finish || flash > 0 || impact > 0)
        {
            string status = finish       ? "灯塔已复明    " + ClockText() + "     ·     R 重新启航"
                            : impact > 0 ? "接近岸线或边界，转向后驶离"
                                         : "航标 " + stage + " 已点亮";
            Round(g, w / 2 - 195, 26, 390, 49, 18, Blue);
            Label(g, status, w / 2, 50, 18, finish || impact <= 0 ? Mint : Amber, true, 1);
        }
        if (paused)
        {
            using (var dim = new SolidBrush(C(0x061421, 129))) g.FillRectangle(dim, 0, 0, w, h);
            float l = w / 2 - 242, t = h / 2 - 188;
            Round(g, l, t, 484, 376, 20, Blue, 246);
            Label(g, "航行暂停", w / 2, t + 41, 27, White, true, 1);
            Label(g, "依次点亮五座航标，让灯塔重新照亮海湾。", w / 2, t + 82, 16, Amber, false, 1);
            string[] a = { "W / S    ·    A / D", "Shift    ·    鼠标拖动 / 滚轮", "C    ·    T    ·    N",
                           "H    ·    F11    ·    F12", "V    ·    R    ·    Esc" };
            string[] b = { "推进 / 倒车    ·    转向", "加速    ·    环视 / 缩放",
                           "切换视角    ·    自动驾驶    ·    昼夜", "隐藏界面    ·    全屏    ·    截图",
                           "镜头复位    ·    重开    ·    退出" };
            for (int i = 0; i < 5; i++)
            {
                Label(g, a[i], l + 24, t + 132 + 38 * i, 14, Muted, true);
                Label(g, b[i], l + 462, t + 132 + 38 * i, 14, White, false, 2);
            }
            Label(g, "按空格键继续航行", w / 2, t + 335, 17, Mint, true, 1);
        }
    }
    void Hud()
    {
        if (panel == null || dirty || time - lastUI > .066f)
        {
            dirty = false;
            lastUI = time;
            int w = 1280, h = (int)(1280f * H / W);
            if (h < 460)
            {
                h = 460;
                w = (int)(460f * W / H);
            }
            if (panel == null || w != panel.Width || h != panel.Height)
            {
                if (panel != null)
                    panel.Dispose();
                panel = new Bitmap(w, h, PixelFormat.Format32bppArgb);
            }
            using (Graphics g = Graphics.FromImage(panel))
            {
                g.Clear(System.Drawing.Color.Transparent);
                PaintHud(g, w, h);
            }
            var bits =
                panel.LockBits(new Rectangle(0, 0, w, h), ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
            glBindTexture(TEX, 1);
            glTexParameteri(TEX, 10241, 9729);
            glTexParameteri(TEX, 10240, 9729);
            glTexImage2D(TEX, 0, 6408, w, h, 0, 32993, 5121, bits.Scan0);
            panel.UnlockBits(bits);
        }
        glEnable(TEX);
        glBindTexture(TEX, 1);
        Col(0xffffff);
        glBegin(QUAD);
        glTexCoord2f(0, 0);
        Vertex(0, 0);
        glTexCoord2f(1, 0);
        Vertex(W, 0);
        glTexCoord2f(1, 1);
        Vertex(W, H);
        glTexCoord2f(0, 1);
        Vertex(0, H);
        glEnd();
        glDisable(TEX);
    }
}
