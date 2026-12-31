using System;
partial class Bay
{
    const float PI = (float)Math.PI, TAU = 2 * PI, DEG = 180 / PI;
    static float Sin(float a) { return (float)Math.Sin(a); }
    static float Cos(float a) { return (float)Math.Cos(a); }
    static float Sqrt(float a) { return (float)Math.Sqrt(a); }
    static float Clamp(float x, float lo, float hi) { return Math.Max(lo, Math.Min(hi, x)); }
    static float Mix(float a, float b, float t) { return a + (b - a) * t; }
    struct V
    {
        public float x, y, z;
        public V(float X, float Y, float Z)
        {
            x = X;
            y = Y;
            z = Z;
        }
        public static V operator +(V a, V b) { return new V(a.x + b.x, a.y + b.y, a.z + b.z); }
        public static V operator -(V a, V b) { return new V(a.x - b.x, a.y - b.y, a.z - b.z); }
        public static V operator *(V a, float t) { return new V(a.x * t, a.y * t, a.z * t); }
        public float Len() { return Sqrt(x * x + y * y + z * z); }
        public V Unit() { return this * (1 / Math.Max(.00001f, Len())); }
        public V Cross(V b) { return new V(y * b.z - z * b.y, z * b.x - x * b.z, x * b.y - y * b.x); }
        public float Dot(V b) { return x * b.x + y * b.y + z * b.z; }
        public void Draw() { glVertex3f(x, y, z); }
    }
    static V Up = new V(0, 1, 0);
    static V Dir(float a) { return new V(Sin(a), 0, -Cos(a)); }
    static V Side(float a) { return new V(Cos(a), 0, Sin(a)); }
    static V RGB(int c) { return new V((c >> 16 & 255) / 255f, (c >> 8 & 255) / 255f, (c & 255) / 255f); }
    static void Color(V c, float a = 1) { glColor4f(c.x, c.y, c.z, a); }
    static void Col(int c, float a = 1) { Color(RGB(c), a); }
    static void Push(float x, float y, float z, float angle = 0)
    {
        glPushMatrix();
        glTranslatef(x, y, z);
        if (angle != 0)
            glRotatef(angle, 0, 1, 0);
    }
    static void Pop() { glPopMatrix(); }
    // 自动按外侧参考方向修正法线，保持低多边形的平面明暗。
    static void Face(V a, V b, V c, V d, V outward)
    {
        V n = (b - a).Cross(c - a).Unit();
        if (n.Dot(outward) < 0)
            n = n * (-1);
        glNormal3f(n.x, n.y, n.z);
        a.Draw();
        b.Draw();
        c.Draw();
        d.Draw();
    }
    static void Box(float x, float y, float z, float w, float h, float l, int color)
    {
        V p = new V(x, y, z), X = new V(w * .5f, 0, 0), Y = Up *(h * .5f), Z = new V(0, 0, l * .5f);
        Col(color);
        glBegin(QUAD);
        for (int i = -1; i <= 1; i += 2)
        {
            V q = p + X * i;
            Face(q - Y - Z, q + Y - Z, q + Y + Z, q - Y + Z, X * i);
            q = p + Y * i;
            Face(q - X - Z, q + X - Z, q + X + Z, q - X + Z, Y * i);
            q = p + Z * i;
            Face(q - X - Y, q + X - Y, q + X + Y, q - X + Y, Z * i);
        }
        glEnd();
    }
    static void Cone(float x, float y, float z, float r, float top, float h, int c, int steps = 16)
    {
        V p = new V(x, y, z), q = p + Up *h;
        Col(c);
        glBegin(QUAD);
        for (int i = 0; i < steps; i++)
        {
            V a = Dir(TAU * i / steps), b = Dir(TAU * (i + 1) / steps);
            Face(p + a * r, p + b * r, q + b * top, q + a * top, a + b);
            if (top > 0)
                Face(q, q + a * top, q + b * top, q, Up);
            Face(p, p + a * r, p + b * r, p, Up * (-1));
        }
        glEnd();
    }
    static void Beam(V a, V b, float radius, int color)
    {
        V u = (b - a).Unit(), v = u.Cross(Math.Abs(u.y) > .95f ? new V(1, 0, 0) : Up).Unit() * radius;
        V w = u.Cross(v);
        Col(color);
        glBegin(QUAD);
        for (int i = 0; i < 6; i++)
        {
            V x = v * Cos(i * TAU / 6) + w * Sin(i * TAU / 6),
              z = v * Cos((i + 1) * TAU / 6) + w * Sin((i + 1) * TAU / 6);
            Face(a + x, a + z, b + z, b + x, x + z);
        }
        glEnd();
    }
    static void Ring(V p, float radius, float thick, int c, int count = 24)
    {
        for (int i = 0; i < count; i++)
            Beam(p + Dir(TAU * i / count) * radius, p + Dir(TAU * (i + 1) / count) * radius, thick, c);
    }
    Random rng = new Random(220);
    float Rand(float l, float h) { return Mix(l, h, (float)rng.NextDouble()); }
    const int Snow = 0xffedcd, Brick = 0xe75339, Ink = 0x25374a, Timber = 0x955337, Gold = 0xffb348;
    void Rock(float x, float y, float z, float r, float h, int color)
    {
        Push(x, y, z, Rand(0, 360));
        glScalef(1, 1, Rand(.72f, 1.2f));
        const int n = 7;
        V[] lo = new V[n], mid = new V[n], hi = new V[n];
        for (int i = 0; i < n; i++)
        {
            V d = Dir(TAU * i / n) * r * Rand(.8f, 1.14f);
            lo[i] = d - Up * .5f;
            mid[i] = d * .91f + Up * (h * Rand(.42f, .78f));
            hi[i] = d * .59f + Up * (h * Rand(.86f, 1));
        }
        glBegin(QUAD);
        for (int i = 0; i < n; i++)
        {
            int j = (i + 1) % n;
            Color(RGB(color) * Rand(.82f, 1.14f));
            V d = Dir(TAU * (i + .5f) / n);
            Face(lo[i], lo[j], mid[j], mid[i], d);
            Face(mid[i], mid[j], hi[j], hi[i], d);
            Face(hi[i], hi[j], Up * h, Up * h, Up);
        }
        glEnd();
        Pop();
    }
    void Pine(float x, float y, float z, float h)
    {
        Push(x, y, z);
        glScalef(h, h, h);
        Cone(0, 0, 0, .048f, .028f, .55f, Timber, 7);
        Cone(0, .2f, 0, .24f, .012f, .46f, 0x164b49, 8);
        Cone(0, .42f, 0, .209f, .01f, .39f, 0x21625a, 8);
        Cone(0, .61f, 0, .145f, .002f, .39f, 0x398067, 8);
        Pop();
    }
    void Lighthouse()
    {
        Push(-2.4f, 1.52f, -.45f);
        Cone(0, 0, 0, 1.25f, 1.19f, .38f, 0x626170, 24);
        for (int i = 0; i < 5; i++)
            Cone(0, .38f + i * 1.03f, 0, 1.05f - i * .092f, 1.05f - (i + 1) * .092f, 1.03f,
                 i % 2 == 0 ? Snow : Brick, 32);
        for (int i = 0; i < 4; i++)
        {
            Push(0, 1.95f + i * .96f, 0, 18 + i * 90);
            Box(0, 0, .91f - i * .085f, .32f, .5f, .09f, Ink);
            Box(0, 0, .967f - i * .085f, .19f, .34f, .032f, 0xffbc57);
            Pop();
        }
        Box(0, .92f, 1.02f, .61f, 1.12f, .11f, Ink);
        Box(0, .86f, 1.092f, .43f, .94f, .04f, 0x237475);
        Box(0, 1.53f, 1.09f, .88f, .11f, .42f, Brick);
        Cone(0, 5.48f, 0, .65f, 1.13f, .28f, Ink, 32);
        Cone(0, 5.76f, 0, 1.16f, 1.16f, .14f, Brick, 32);
        Cone(0, 5.9f, 0, .67f, .67f, .22f, Ink);
        for (int i = 0; i < 16; i++)
        {
            V p = Dir(TAU * i / 16) * 1.07f;
            Beam(p + Up * 5.9f, p + Up * 6.39f, .024f, Ink);
            if (i % 2 == 0)
                Beam(p * .56f + Up * 6.1f, p * .56f + Up * 7.12f, .05f, Ink);
        }
        Ring(Up * 6.38f, 1.07f, .034f, Ink);
        Ring(Up * 6.15f, 1.07f, .018f, Ink);
        Cone(0, 7.08f, 0, .84f, .84f, .115f, Ink, 24);
        Cone(0, 7.19f, 0, .86f, .1f, .54f, Brick, 24);
        Cone(0, 7.7f, 0, .085f, .024f, .56f, Gold);
        Pop();
    }
    void House(float x, float y, float z, float angle)
    {
        Push(x, y, z, angle);
        Box(0, .55f, 0, 1.91f, 1.18f, 1.45f, 0xf6c488);
        for (int i = -1; i <= 1; i += 2)
        {
            Push(0, 1.43f, i * .45f);
            glRotatef(i * 36, 1, 0, 0);
            Box(0, 0, 0, 2.24f, .15f, 1.18f, 0x983d32);
            for (int j = -4; j <= 4; j++)
                Box(.232f * j, .085f, 0, .045f, .025f, 1.19f, Brick);
            Pop();
            Box(i * .91f, .57f, .74f, .077f, 1.15f, .09f, Timber);
            Box(i * .962f, .65f, 0, .06f, .56f, .62f, Ink);
            glDisable(LIGHT);
            Box(i * 1.005f, .65f, 0, .035f, .42f, .47f, 0xffbb58);
            glEnable(LIGHT);
            Col(0xffcb87);
            glBegin(TRI);
            glNormal3f(i, 0, 0);
            glVertex3f(i * .955f, 1.12f, -.77f);
            glVertex3f(i * .955f, 1.12f, .77f);
            glVertex3f(i * .955f, 1.78f, 0);
            glEnd();
        }
        Box(-.52f, .48f, .74f, .44f, .96f, .08f, 0x29606a);
        Box(.34f, .68f, .74f, .7f, .57f, .08f, Ink);
        glDisable(LIGHT);
        Box(.34f, .68f, .795f, .58f, .44f, .035f, 0xffc060);
        glEnable(LIGHT);
        Box(.34f, .68f, .824f, .058f, .5f, .03f, Timber);
        Box(.63f, 1.75f, -.2f, .27f, .85f, .3f, Timber);
        Box(.63f, 2.16f, -.2f, .37f, .11f, .4f, Ink);
        Pop();
    }
    void Island()
    {
        Cone(-1, -.65f, 0, 5.1f, 4.25f, 2.04f, 0x535465, 24);
        Cone(-1, 1.38f, 0, 4.26f, 3.97f, .21f, 0x7c994d, 24);
        for (int i = 0; i < 48; i++)
        {
            V p = Dir(TAU * i / 48) * Rand(4.2f, 4.78f);
            Rock(p.x - 1, -.22f, p.z, Rand(.48f, 1.18f), Rand(.8f, 1.9f), i % 3 == 0 ? 0x726778 : 0x505665);
        }
        for (int i = 0; i < 24; i++)
        {
            V p = Dir(Rand(0, TAU)) * Rand(2.7f, 3.98f);
            if (p.z < .15f || p.x < -1.96f || p.x > 2.4f)
                Pine(p.x - 1, 1.51f, p.z, Rand(1.32f, 3.76f));
        }
        Lighthouse();
        House(.22f, 1.59f, 1.34f, -14);
        House(1.48f, 1.58f, -1.01f, 42);
        for (int j = 0; j < 17; j++)
        {
            float z = 2.43f + j * .271f, y = Math.Max(.56f, 1.61f - j * .106f);
            Box(.05f, y, z, 1.34f, .14f, .252f, j % 2 == 0 ? 0xc38351 : 0xad6944);
            if (j % 4 == 0)
                for (int s = -1; s <= 1; s += 2)
                {
                    Cone(.05f + s * .59f, -.42f, z, .092f, .092f, y + 1, Timber, 9);
                    Cone(.05f + s * .59f, y + .42f, z, .098f, .098f, .1f, Snow, 9);
                }
        }
        for (int i = 0; i < 62; i++)
        {
            V p = Dir(Rand(0, TAU)) * Rand(1.35f, 3.92f);
            if (Math.Abs(p.x - 1) < .8f)
                continue;
            for (int k = 0; k < 3; k++)
                Cone(p.x - 1 + Rand(-.2f, .2f), 1.58f, p.z, .051f, .006f, Rand(.09f, .31f),
                     i % 2 == 0 ? 0xffb63e : 0xb4c550, 5);
        }
    }
}
