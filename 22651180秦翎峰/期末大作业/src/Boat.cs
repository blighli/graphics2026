using System;
partial class Bay
{
    // Cross sections form a flared hull with a raised bow.
    void Hull(float bottom, float top, float r, float r2, int color)
    {
        float[] x = { 0, .41f, .56f, .52f, .38f, -.38f, -.52f, -.56f, -.41f };
        float[] z = { -1.43f, -.94f, -.24f, .88f, 1.13f, 1.13f, .88f, -.24f, -.94f };
        V[] a = new V[x.Length], b = new V[x.Length];
        for (int i = 0; i < x.Length; i++)
        {
            float rise = .14f * Math.Max(0, -z[i] - .3f);
            a[i] = new V(x[i] * r, bottom + rise, z[i] * r);
            b[i] = new V(x[i] * r2, top + rise, z[i] * r2);
        }
        Col(color);
        glBegin(QUAD);
        for (int i = 0; i < x.Length; i++)
        {
            int j = (i + 1) % x.Length;
            Face(a[i], a[j], b[j], b[i], new V(x[i] + x[j], 0, z[i] + z[j]));
            Face(Up * top, b[i], b[j], Up * top, Up);
        }
        glEnd();
    }
    void BoatMesh()
    {
        Hull(-.31f, .18f, .72f, 1, 0x172c45);
        Hull(.18f, .42f, 1, 1.04f, 0xff5324);
        Hull(.42f, .49f, 1.065f, 1.065f, Snow);
        Hull(.495f, .52f, .96f, .96f, Timber);
        Box(0, .755f, -.04f, .86f, .52f, 1.02f, 0xff982e);
        Box(0, 1.085f, -.075f, .78f, .45f, .9f, Snow);
        for (int s = -1; s <= 1; s += 2)
        {
            Box(.188f * s, 1.11f, .384f, .303f, .303f, .027f, 0x17394a);
            Box(.188f * s, 1.11f, -.535f, .303f, .303f, .027f, 0x235368);
            Box(.402f * s, 1.12f, -.076f, .03f, .299f, .69f, 0x153b51);
            Box(.421f * s, 1.12f, -.054f, .041f, .32f, .048f, Snow);
            Cone(.42f * s, .55f, .92f, .038f, .038f, .32f, Ink, 8);
            Beam(new V(.42f * s, .87f, .92f), new V(.49f * s, .87f, .34f), .024f, Snow);
            for (int k = 0; k < 2; k++)
            {
                Push(.569f * s, .35f, k * .92f - .38f);
                glRotatef(90, 0, 0, 1);
                Ring(new V(), .128f, .049f, Ink, 12);
                Pop();
            }
        }
        Box(0, 1.35f, -.05f, .982f, .108f, 1.13f, 0xf64d21);
        Box(0, 1.419f, -.05f, .94f, .033f, 1.06f, 0xffb234);
        Cone(0, 1.4f, -.12f, .034f, .025f, .67f, Ink, 8);
        Cone(0, 2.05f, -.12f, .064f, .052f, .087f, Gold, 8);
        Cone(-.22f, 1.43f, .21f, .103f, .1f, .32f, Ink, 10);
        Cone(-.22f, 1.7f, .21f, .12f, .11f, .084f, Snow, 10);
        Push(0, .787f, .517f);
        glRotatef(90, 1, 0, 0);
        for (int i = 0; i < 16; i++)
            Beam(Dir(i * TAU / 16) * .205f, Dir((i + 1) * TAU / 16) * .205f, .054f, i % 4 < 2 ? Brick : Snow);
        Pop();
        for (int i = -1; i <= 1; i += 2)
        {
            Beam(new V(0, 1, -1.29f), new V(.46f * i, .84f, -.58f), .018f, Snow);
            Beam(new V(.46f * i, .84f, -.58f), new V(.46f * i, .51f, -.58f), .018f, Snow);
        }
        Beam(new V(0, .56f, -1.29f), new V(0, 1, -1.29f), .02f, Snow);
    }
    void DrawBoat()
    {
        float baseY = Wave(pos.x, pos.z) + .014f;
        Push(pos.x, baseY, pos.z, -yaw * DEG);
        float slope = HeightAt(pos + Dir(yaw)) - HeightAt(pos - Dir(yaw));
        float roll = HeightAt(pos + Side(yaw) * .55f) - HeightAt(pos - Side(yaw) * .55f);
        glRotatef(slope * 26 + speed * .58f, 1, 0, 0);
        glRotatef(roll * 44, 0, 0, 1);
        glCallList(2);
        glDisable(LIGHT);
        Col(0xff4c21);
        glBegin(QUAD);
        for (int i = 0; i < 7; i++)
        {
            float t = i / 7f, u = (i + 1) / 7f;
            V a = new V(.12f * t * Sin(time * 7 - 6 * t), 2.024f - t * .06f, -.12f + t * .69f);
            V b = new V(.12f * u * Sin(time * 7 - 6 * u), 2.024f - u * .06f, -.12f + u * .69f);
            a.Draw();
            b.Draw();
            (b - Up * ((1 - u) * .265f)).Draw();
            (a - Up * ((1 - t) * .265f)).Draw();
        }
        glEnd();
        Box(.416f, 1.45f, 0, .09f, .08f, .1f, 0x56ff9a);
        Box(-.416f, 1.45f, 0, .09f, .08f, .1f, 0xff3333);
        glEnable(LIGHT);
        Pop();
    }
}
