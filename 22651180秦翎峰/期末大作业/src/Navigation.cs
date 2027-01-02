using System;
using System.Collections.Generic;
using System.Windows.Forms;

partial class Bay
{
    const float Trigger = 1.85f;
    static V[] Route = { new V(8, 0, 7), new V(10.8f, 0, -5), new V(-1, 0, -13), new V(-12.7f, 0, -5),
                         new V(-10, 0, 7) };
    static V Center = new V(-1, 0, 0);
    V pos;
    float orbit, yaw, speed, time, night, elapsed, winTime, rot, zoom, pitch, lookYaw, flash, impact;
    int stage, view, bumps;
    bool paused, auto, dark, hide, drag, finish;
    HashSet<Keys> down = new HashSet<Keys>();
    bool Held(Keys a, Keys b) { return down.Contains(a) || down.Contains(b); }
    static float Wrap(float a) { return (float)Math.Atan2(Sin(a), Cos(a)); }
    void Reset()
    {
        pos = new V(0, 0, 11.7f);
        yaw = .94f;
        speed = time = night = elapsed = winTime = rot = flash = impact = 0;
        stage = view = bumps = 0;
        paused = auto = dark = hide = drag = finish = false;
        zoom = 1;
        pitch = 0;
        lookYaw = orbit = 0;
        trails.Clear();
        sparks.Clear();
        down.Clear();
        fx = new Random(180);
        dirty = true;
    }
    void Press(Keys k)
    {
        if (!down.Add(k))
            return;
        switch (k)
        {
        case Keys.Escape:
            Close();
            break;
        case Keys.R:
            Reset();
            break;
        case Keys.F1:
        case Keys.Space:
            paused = !paused;
            break;
        case Keys.T:
            if (finish)
                Reset();
            auto = !auto;
            paused = false;
            break;
        case Keys.N:
            dark = !dark;
            break;
        case Keys.V:
            rot = pitch = 0;
            zoom = 1;
            break;
        case Keys.H:
            hide = !hide;
            break;
        case Keys.C:
            view = (view + 1) % 3;
            rot = pitch = 0;
            zoom = 1;
            lookYaw = yaw;
            break;
        case Keys.F11:
            FullScreen();
            break;
        case Keys.F12:
            capture = true;
            break;
        case Keys.W:
        case Keys.S:
        case Keys.A:
        case Keys.D:
        case Keys.Up:
        case Keys.Down:
        case Keys.Left:
        case Keys.Right:
            auto = false;
            break;
        }
        dirty = true;
    }
    // Fixed 120 Hz integration keeps the turn radius independent of refresh rate.
    void TickSim(float dt)
    {
        if (paused)
            return;
        time += dt;
        night += ((dark ? 1 : 0) - night) * (1 - (float)Math.Exp(-1.65f * dt));
        impact = Math.Max(0, impact - dt);
        flash = Math.Max(0, flash - dt);
        float throttle = (Held(Keys.W, Keys.Up) ? 1 : 0) - (Held(Keys.S, Keys.Down) ? 1 : 0);
        float steer = (Held(Keys.Right, Keys.D) ? 1 : 0) - (Held(Keys.Left, Keys.A) ? 1 : 0);
        float desired = throttle * (throttle < 0 ? 2.15f : down.Contains(Keys.ShiftKey) ? 7.2f : 4.9f);
        if (auto && !finish)
        {
            V delta = Route[stage] - pos;
            V toCenter = Center - pos;
            float angle = (float)Math.Atan2(delta.x, -delta.z);
            // From an arbitrary restart, steer round the island instead of crossing land.
            float along = Clamp(toCenter.Dot(delta) / Math.Max(.001f, delta.Dot(delta)), 0, 1);
            if (toCenter.Len() < 8.65f)
            {
                angle = (float)Math.Atan2(-toCenter.x, toCenter.z);
            }
            else if ((toCenter - delta * along).Len() < 8.85f)
            {
                float inward = (float)Math.Atan2(toCenter.x, -toCenter.z);
                float avoid = (float)Math.Asin(Math.Min(1, 9.15f / toCenter.Len())) +
                              Clamp((9.15f - toCenter.Len()) * .37f, 0, .88f);
                angle = inward + (Wrap(angle - inward) >= 0 ? avoid : -avoid);
            }
            float error = Wrap(angle - yaw);
            steer = Clamp(error * 2.3f, -1, 1);
            desired = 4.25f * Clamp(1 - Math.Abs(error) * .9f, 0, 1);
        }
        if (finish)
        {
            winTime += dt;
            if (auto)
            {
                desired = steer = 0;
            }
        }
        else if (auto || Math.Abs(throttle) > 0 || elapsed > 0)
            elapsed += dt;
        yaw = Wrap(yaw + steer * dt * 1.73f);
        speed += Clamp(desired - speed, -4.4f * dt, 3.7f * dt);
        pos += Dir(yaw) * (speed * dt);
        // Player hull and obstacles are approximated by horizontal circles.
        Limit(Center, 6.82f, false);
        Limit(new V(.05f, 0, 6.35f), 1.88f, false);
        Limit(Center, 18.6f, true);
        if (!finish && (Route[stage] - pos).Len() < Trigger)
        {
            Burst(Route[stage], 42);
            stage++;
            flash = 1.8f;
            dirty = true;
            if (stage == Route.Length)
            {
                finish = true;
                dark = true;
                Burst(new V(-2.4f, 8.5f, -.45f), 95);
            }
        }
        if (finish && winTime < 7 && (int)(winTime * 1.25f) != (int)((winTime - dt) * 1.25f))
            Burst(new V(Fx(-7, 4), Fx(6, 10), Fx(-4, 3)), 68);
        // Keep the boat on the visible side of the island as it passes behind the tower.
        float targetOrbit = finish ? 0 : .086f - (float)Math.Atan2(pos.x - Center.x, pos.z);
        orbit = Wrap(orbit + Clamp(Wrap(targetOrbit - orbit) * 2.8f, -.72f, .72f) * dt);
        lookYaw = Wrap(lookYaw + Wrap(yaw - lookYaw) * Math.Min(1, 4 * dt));
        UpdateFX(dt);
    }
    void Limit(V c, float radius, bool outer)
    {
        V offset = pos - c;
        float r = offset.Len();
        if (outer ? r > radius : r < radius)
        {
            pos = c + offset.Unit() * radius;
            if (impact <= 0 && Math.Abs(speed) > .55f)
            {
                bumps++;
                impact = 1;
                dirty = true;
            }
            speed *= .16f;
        }
    }
    struct Particle
    {
        public V p, v;
        public float life;
    }
    Random fx;
    List<Particle> sparks = new List<Particle>(), trails = new List<Particle>();
    float Fx(float l, float h) { return Mix(l, h, (float)fx.NextDouble()); }
    void Burst(V p, int count)
    {
        for (int j = 0; j < count; j++)
        {
            V v = Dir(Fx(0, TAU)) * Fx(.3f, 3.8f) + Up * Fx(1.6f, 5);
            sparks.Add(new Particle { p = p + Up * .7f, v = v, life = Fx(.55f, 1.6f) });
        }
    }
    void UpdateFX(float dt)
    {
        if (Math.Abs(speed) > .4f && fx.NextDouble() < Math.Abs(speed) * .16f)
        {
            int s = fx.Next(2) * 2 - 1;
            trails.Add(new Particle { p = pos - Dir(yaw) * (.79f * Math.Sign(speed)) + Side(yaw) * (.34f * s),
                                      v = Side(yaw) * (s * Fx(.33f, 1.05f)), life = Fx(.65f, 1.82f) });
        }
        for (int k = 0; k < 2; k++)
        {
            var list = k == 0 ? trails : sparks;
            for (int i = list.Count - 1; i >= 0; i--)
            {
                Particle p = list[i];
                p.life -= dt;
                p.p += p.v * dt;
                if (k == 1)
                    p.v.y -= 5.5f * dt;
                if (p.life <= 0 || p.p.y < -.2f)
                    list.RemoveAt(i);
                else
                    list[i] = p;
            }
        }
    }
}
