using System;
partial class Bay
{
    V eye, forward, right, skyUp, sun, lightPos = new V(-2.4f, 8.12f, -.45f);
    float focal;
    V Blend(int day, int dusk) { return RGB(day) * (1 - night) + RGB(dusk) * night; }
    void Camera()
    {
        float a = (view == 0 ? orbit : lookYaw) + rot;
        V aim;
        if (view == 0)
        {
            aim = Center * .70f + pos * .30f + Up * 3.16f;
            float range = (pos - Center).Len();
            float zoomLimit = Math.Max(zoom, .056f * range);
            float elevation = .193f + pitch;
            eye =
                aim - Dir(a) * (22.9f * zoomLimit * Cos(elevation)) + Up * (22.9f * zoomLimit * Sin(elevation));
        }
        else if (view == 1)
        {
            aim = pos + Up * 1.04f + Dir(a) * 1.4f;
            float elev = .33f + pitch;
            eye = aim - Dir(a) * (7.9f * zoom * Cos(elev)) + Up * (7.9f * zoom * Sin(elev));
            // Raise the chase camera when it would pass through the island.
            V flat = eye - Center;
            flat.y = 0;
            eye.y = Math.Max(eye.y, 1.5f + 10 * Clamp((8 - flat.Len()) / 4, 0, 1));
        }
        else
        {
            eye = pos + Dir(yaw) * .63f + Up * (1.69f + HeightAt(pos) * .6f);
            aim = eye + Dir(yaw + rot) + Up * (pitch - .078f);
        }
        forward = (aim - eye).Unit();
        right = forward.Cross(Up).Unit();
        skyUp = right.Cross(forward);
        focal = H / (view == 0 ? .89f : view == 1 ? .97f : 1.08f * zoom);
        sun = new V(.415f, .125f, -1).Unit();
    }
    bool Project(V p, out float x, out float y)
    {
        V d = p - eye;
        float z = forward.Dot(d);
        x = W / 2 + right.Dot(d) * focal / Math.Max(.01f, z);
        y = H / 2 - skyUp.Dot(d) * focal / Math.Max(.01f, z);
        return z > .1f;
    }
    void Screen()
    {
        glMatrixMode(PROJ);
        glLoadIdentity();
        glOrtho(0, W, H, 0, -1, 1);
        glMatrixMode(MODEL);
        glLoadIdentity();
        glDisable(DEPTH);
        glDisable(LIGHT);
        glDisable(FOG);
        glEnable(BLEND);
    }
    void Vertex(float x, float y) { glVertex3f(x, y, 0); }
    void Glow(float x, float y, float r, V color, float alpha, float edge = 0)
    {
        glBegin(FAN);
        Color(color, alpha);
        Vertex(x, y);
        Color(color, edge);
        for (int i = 0; i <= 48; i++)
            Vertex(x + Cos(i * TAU / 48) * r, y + Sin(i * TAU / 48) * r);
        glEnd();
    }
    void Sky()
    {
        Screen();
        V top = Blend(0x436db0, 0x070f29), low = Blend(0xffaa7b, 0x445681), haze = Blend(0xffdc98, 0x4e678b);
        float horizon = H * .5f + forward.y * focal / Math.Max(.1f, skyUp.y);
        glBegin(STRIP);
        for (int i = 0; i <= 42; i++)
        {
            float y = H * i / 42f, k = Clamp((horizon - y) / (.43f * H), 0, 1);
            V color = top * k + low * (1 - k);
            float t = Clamp(1 - k * 6, 0, 1);
            Color(color * (1 - t) + haze * t);
            Vertex(0, y);
            Vertex(W, y);
        }
        glEnd();
        float sx, sy;
        if (Project(eye + sun * 90, out sx, out sy))
        {
            V tint = Blend(0xffb555, 0x70ccff);
            Glow(sx, sy, focal * .33f, tint, .38f);
            Glow(sx, sy, focal * .115f, tint, .68f);
            Glow(sx, sy, focal * .047f, Blend(0xfff4c0, 0xe3fcff), 1, 1);
        }
        if (night > .02f)
            foreach (V star in stars)
            {
                if (Project(eye + star * 100, out sx, out sy) && sx > 0 && sx < W && sy > 0 && sy < horizon - 5)
                    Glow(sx, sy, 1.65f + Sin(star.x * 432) * .78f, RGB(0xffffff),
                         night * (.73f + .26f * Sin(time * 2 + star.y * 500)));
            }
    }
    V[] stars = new V[1100];
    void SceneLists()
    {
        glNewList(1, 4864);
        Island();
        glEndList();
        glNewList(2, 4864);
        BoatMesh();
        glEndList();
        glNewList(3, 4864);
        for (int i = 0; i < 88; i++)
        {
            V p = Dir(i * TAU / 88) * Rand(44, 69);
            float h = Rand(3, 13) * (p.z < 0 ? .64f : 1);
            Rock(p.x, -.7f, p.z, Rand(5, 11), h, 0x595777);
        }
        for (int i = 0; i < 14; i++)
        {
            V p = Dir(i * TAU / 14 + .17f) * Rand(27, 38);
            if (p.z > 14)
                continue;
            float r = Rand(1.8f, 4);
            Rock(p.x, -.32f, p.z, r, 1.82f, 0x455267);
            for (int j = 0; j < 5; j++)
                Pine(p.x + Rand(-.5f, .5f) * r, 1.17f, p.z + Rand(-.4f, .4f) * r, Rand(1, 4.6f));
        }
        glEndList();
        for (int i = 0; i < stars.Length; i++)
            stars[i] = Dir(Rand(0, TAU)) + Up * Rand(.015f, .97f);
    }
    void BeginWorld()
    {
        glMatrixMode(PROJ);
        glLoadIdentity();
        double v = .05 * H / (2 * focal), u = v * W / H;
        glFrustum(-u, u, -v, v, .05, 155);
        glMatrixMode(MODEL);
        glLoadIdentity();
        glMultMatrixf(new float[] { right.x, skyUp.x, -forward.x, 0, right.y, skyUp.y, -forward.y, 0, right.z,
                                    skyUp.z, -forward.z, 0, 0, 0, 0, 1 });
        glTranslatef(-eye.x, -eye.y, -eye.z);
        glEnable(DEPTH);
        glEnable(FOG);
        V fog = Blend(0xffbea0, 0x26365e);
        glFogfv(2918, new float[] { fog.x, fog.y, fog.z, 1 });
        glFogf(2915, 18);
        glFogf(2916, 73);
        glLightfv(LIGHT0, 4611, new float[] { .5f, .88f, .34f, 0 });
        glLightfv(LIGHT0, 4608,
                  new float[] { Mix(.59f, .21f, night), Mix(.55f, .29f, night), Mix(.6f, .49f, night), 1 });
        glLightfv(LIGHT0, 4609,
                  new float[] { Mix(.69f, .27f, night), Mix(.58f, .34f, night), Mix(.44f, .43f, night), 1 });
        glLightfv(LIGHT0, 4610, new float[] { 0, 0, 0, 1 });
    }
    // Identical analytic wave height is sampled by the mesh, hull and buoys.
    float Wave(float x, float z)
    {
        return .103f * Sin(x * .61f + z * .49f + time * 1.41f) +
               .062f * Sin(z * 1.18f - x * .44f - time * 1.8f) +
               .029f * Sin(x * 1.84f + z * 1.47f + time * 2.12f);
    }
    float HeightAt(V p) { return Wave(p.x, p.z); }
    const int N = 157;
    float[] points = new float[N * N * 6], sea = new float[(N - 1) * (N * 2 + 2) * 6];
    float[] axis = new float[N];
    void Ocean()
    {
        glDisable(LIGHT);
        V shallow = Blend(0x41b7ad, 0x145574), deep = Blend(0x18527e, 0x081d41),
          shine = Blend(0xffcc83, 0x8db8ed);
        for (int i = 0; i < N; i++)
        {
            float t = i - N / 2;
            axis[i] = t * .34f + (float)Math.Pow(t / 78, 7) * 70;
        }
        for (int j = 0; j < N; j++)
            for (int i = 0; i < N; i++)
            {
                float x = axis[i], z = axis[j], y = Wave(x, z);
                float dist = Sqrt((x + 1) * (x + 1) + z * z);
                float fade = Clamp(1.33f - dist * .053f + .128f * Sin(.8f * x + z * .6f) + y * 1.5f, 0, 1);
                V c = deep * (1 - fade) + shallow * fade;
                float noise = Sin(i * 74.81f + j * 35.19f + Sin(i * 3 + j * 1.2f) * 36);
                c = c * (.89f + .065f * noise + .64f * y);
                float d = Math.Abs(x - eye.x + .415f * (z - eye.z) + .48f * Sin(z * 2 + time));
                float track = Clamp(1 - d / (.75f + Math.Abs(z - eye.z) * .095f), 0, 1) *
                              Clamp((eye.z - z - 6) * .065f, 0, 1);
                float glint = Clamp(.45f + noise * .22f + Sin(z * 4 - time * 2 + x * .6f) * .48f, 0, 1) * track;
                c = c * (1 - glint) + shine * glint;
                if (dist < 6.08f + .3f * Sin(3 * x - z + time))
                    c = c * .61f;
                int k = (j * N + i) * 6;
                points[k] = c.x;
                points[k + 1] = c.y;
                points[k + 2] = c.z;
                points[k + 3] = x;
                points[k + 4] = y;
                points[k + 5] = z;
            }
        int start = 0;
        for (int j = 0; j < N - 1; j++)
            for (int i = -1; i <= N; i++)
            {
                int idx = i < 0 ? 0 : i >= N ? N - 1 : i;
                for (int a = 0; a < 2; a++)
                {
                    if (i < 0 && a == 1 || i == N && a == 0)
                        continue;
                    int k = ((j + a) * N + idx) * 6;
                    for (int b = 0; b < 6; b++)
                        sea[start++] = points[k + b];
                }
            }
        DrawSea();
    }
    // Pin the interleaved array throughout the OpenGL draw call.
    void DrawSea()
    {
        var pin = System.Runtime.InteropServices.GCHandle.Alloc(
            sea, System.Runtime.InteropServices.GCHandleType.Pinned);
        try
        {
            glInterleavedArrays(0x2A24, 0, sea);
            glDrawArrays(STRIP, 0, sea.Length / 6);
            glDisableClientState(32884);
            glDisableClientState(32886);
        }
        finally
        {
            pin.Free();
        }
    }
    void Buoys()
    {
        for (int i = 0; i < Route.Length; i++)
        {
            V p = Route[i];
            float y = HeightAt(p);
            bool active = i == stage, done = i < stage;
            int color = done ? 0x65ffe6 : active ? 0xffc451 : 0xc4d4e3;
            float dip = Clamp(1.85f - (pos - p).Len(), 0, 1) * 1.75f;
            Push(p.x, y - dip, p.z);
            Cone(0, -.24f, 0, .42f, .54f, .4f, Ink);
            Cone(0, .16f, 0, .54f, .39f, .21f, done ? 0x27b7a5 : Brick);
            Cone(0, .37f, 0, .234f, .138f, .56f, Snow);
            Cone(0, .91f, 0, .22f, .22f, .08f, Ink);
            glDisable(LIGHT);
            Cone(0, 1, 0, .158f, .145f, .29f, color, 12);
            Cone(0, 1.29f, 0, .205f, 0, .14f, Ink, 12);
            if (active || done)
            {
                Ring(Up * (.14f + dip), active ? Trigger : .68f, .043f, color, 44);
                if (active)
                {
                    Push(0, 2.23f + .14f * Sin(3 * time), 0, time * 78);
                    Cone(0, -.43f, 0, .001f, .31f, .43f, color, 4);
                    Cone(0, 0, 0, .31f, .001f, .36f, 0xffedb0, 4);
                    Pop();
                }
            }
            glEnable(LIGHT);
            Pop();
        }
    }
    void Birds()
    {
        for (int i = 0; i < 9; i++)
        {
            float a = time * (.26f + .009f * i) + i * 1.7f;
            V p = Center + Dir(a) * (5 + i % 4 * 1.3f) + Up * (5.7f + i * .42f + .32f * Sin(a * 3));
            Push(p.x, p.y, p.z, -a * DEG);
            float rise = .165f * Sin(5.5f * time + i);
            Color(Blend(0xfff8dd, 0xa6b8cc));
            glBegin(TRI);
            for (int s = -1; s <= 1; s += 2)
            {
                glVertex3f(-.19f, 0, 0);
                glVertex3f(.15f, 0, 0);
                glVertex3f(-.085f, rise + .06f, s * .47f);
            }
            glEnd();
            Pop();
        }
    }
    void Halo(V p, float size, int col, float power)
    {
        glBegin(FAN);
        Col(col, power);
        p.Draw();
        Col(col, 0);
        for (int i = 0; i <= 32; i++)
            (p + (right * Cos(TAU * i / 32) + skyUp * Sin(TAU * i / 32)) * size).Draw();
        glEnd();
    }
    void Effects()
    {
        glDisable(LIGHT);
        glDepthMask(0);
        // Wave-following foam around the rocks and a soft contact patch under the keel.
        glBegin(FAN);
        Col(0x062a40, .68f);
        (pos + Up * (HeightAt(pos) + .05f)).Draw();
        for (int i = 0; i <= 32; i++)
        {
            float a = TAU * i / 32;
            V q = pos + Dir(yaw) * (1.84f * Cos(a)) + Side(yaw) * (.95f * Sin(a));
            Col(0x062a40, 0);
            (q + Up * (HeightAt(q) + .052f)).Draw();
        }
        glEnd();
        glBegin(QUAD);
        for (int i = 0; i < 180; i++)
        {
            float a = TAU * i / 180;
            float k = Sin(a * 17 + time * 1.4f) + .6f * Sin(a * 24 - time);
            float width = .036f + .031f * Cos(a * 11 + time);
            float r = 5.32f + k * .22f + .22f * Sin(time * 1.4f + a * 5);
            V p = Center + Dir(a) * r, q = Center + Dir(a + .042f) * r;
            V b = q + Dir(a) * (width * 2), d = p + Dir(a) * width;
            Col(0xb3efdf, .26f + .18f * Sin(a * 13 + time * 2));
            (p + Up * (HeightAt(p) + .036f)).Draw();
            (q + Up * (HeightAt(q) + .036f)).Draw();
            (b + Up * (HeightAt(b) + .036f)).Draw();
            (d + Up * (HeightAt(d) + .036f)).Draw();
        }
        glEnd();
        glBegin(QUAD);
        for (int j = 0; j < 1300; j++)
        {
            float x = 20 * Sin(j * 27.12f), z = 19 * Sin(j * 5.78f);
            float y = Wave(x, z) + .041f;
            Col(0xddfbfe, Clamp((y - .054f) * 3.9f, 0, .62f));
            float l = .26f + .25f * Cos(j * 2);
            glVertex3f(x - l, y, z);
            glVertex3f(x, y + .01f, z - .04f);
            glVertex3f(x + l, y, z);
            glVertex3f(x, y + .01f, z + .04f);
        }
        foreach (var p in trails)
        {
            V a = p.p;
            a.y = HeightAt(a) + .035f;
            float s = .038f + .068f * p.life;
            Col(0xd9ffff, Clamp(.46f * p.life, 0, .77f));
            for (int i = 0; i < 4; i++)
                (a + Dir(i * PI * .5f) * s).Draw();
        }
        glEnd();
        glBlendFunc(770, 1);
        for (int i = 0; i < Route.Length; i++)
        {
            V p = Route[i] + Up * (1.15f + HeightAt(Route[i]));
            if (i <= stage && (pos - Route[i]).Len() > 1.6f)
                Halo(p, .76f, i == stage ? 0xff9631 : 0x27ffcc, .66f);
            if (i == stage)
                Halo(p + Up * (1.08f + .14f * Sin(3 * time)), .96f, 0xff9631, .5f);
        }
        foreach (var p in sparks)
            Halo(p.p, .124f, p.life > .6f ? 0xffc453 : 0x8affeb, Math.Min(1, p.life * 3));
        Push(lightPos.x, lightPos.y, lightPos.z);
        Cone(0, -.43f, 0, .38f, .38f, .9f, finish ? 0xffeb9e : 0x795d53);
        Pop();
        if (finish)
        {
            Halo(lightPos, 1.65f, 0xffb22e, .95f);
            for (int k = 0; k < 2; k++)
            {
                V d = Dir(time * .82f + k * PI), s = d.Cross(Up);
                glBegin(QUAD);
                for (int j = 0; j < 28; j++)
                {
                    V a = s * Cos(TAU * j / 28) + Up * Sin(TAU * j / 28);
                    V b = s * Cos(TAU * (j + 1) / 28) + Up * Sin(TAU * (j + 1) / 28);
                    Col(0xffd568, .17f);
                    (lightPos + a * .21f).Draw();
                    (lightPos + b * .21f).Draw();
                    Col(0xffe598, 0);
                    (lightPos + d * 33 + b * 3 - Up * 1.8f).Draw();
                    (lightPos + d * 33 + a * 3 - Up * 1.8f).Draw();
                }
                glEnd();
            }
        }
        glBlendFunc(770, 771);
        glDepthMask(1);
    }
    void Render()
    {
        glViewport(0, 0, W, H);
        glClearColor(0, 0, 0, 1);
        glClear(16640);
        Camera();
        Sky();
        BeginWorld();
        Ocean();
        glEnable(LIGHT);
        glCallList(3);
        glCallList(1);
        Buoys();
        DrawBoat();
        glDisable(LIGHT);
        Birds();
        Effects();
        Screen();
        if (!hide || paused)
            Hud();
    }
}
