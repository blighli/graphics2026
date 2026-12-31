// 暮湾航标 | 22651180 秦翎峰
using System;
using System.Windows.Forms;
using System.IO;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Drawing;

partial class Bay
{
    int W = 1280, H = 800, oldX, oldY;
    bool capture, ready, full, dirty;
    Rectangle restore;
    Stopwatch clock = new Stopwatch();
    double last, acc;
    Timer timer = new Timer { Interval = 1 };
    string root = AppDomain.CurrentDomain.BaseDirectory;
    Bay()
    {
        Text = "暮湾航标   /   TIDEKEEPER";
        StartPosition = FormStartPosition.CenterScreen;
        AutoScaleMode = AutoScaleMode.None;
        SetStyle(ControlStyles.Opaque | ControlStyles.AllPaintingInWmPaint | ControlStyles.UserPaint, true);
        var bounds = ScreenArea();
        W = Math.Min(W, bounds.Width - 48);
        H = Math.Min(H, bounds.Height - 80);
        ClientSize = new Size(W, H);
        MinimumSize = new Size(800, 530);
        KeyPreview = true;
        KeyDown += (s, e) =>
        {
            Press(e.KeyCode);
            e.Handled = true;
        };
        KeyUp += (s, e) => down.Remove(e.KeyCode);
        Deactivate += (s, e) =>
        {
            down.Clear();
            drag = false;
        };
        Resize += (s, e) =>
        {
            if (ClientSize.Width > 0 && ClientSize.Height > 0)
            {
                W = ClientSize.Width;
                H = ClientSize.Height;
                dirty = true;
            }
        };
        MouseDown += (s, e) =>
        {
            drag = true;
            oldX = e.X;
            oldY = e.Y;
        };
        MouseUp += (s, e) => drag = false;
        MouseMove += (s, e) =>
        {
            if (!drag)
                return;
            rot = Wrap(rot + (e.X - oldX) * .006f);
            pitch = Clamp(pitch + (e.Y - oldY) * .004f, view == 2 ? -.55f : -.135f, view == 2 ? .65f : .92f);
            oldX = e.X;
            oldY = e.Y;
            dirty = true;
        };
        MouseWheel += (s, e) =>
        { zoom = Clamp(zoom * (float)Math.Exp(-e.Delta * .00085), view == 0 ? .7f : .6f, 1.63f); };
        timer.Tick += (s, e) => Frame();
    }
    Rectangle ScreenArea() { return System.Windows.Forms.Screen.PrimaryScreen.WorkingArea; }
    void FullScreen()
    {
        if (!full)
        {
            restore = Bounds;
            WindowState = FormWindowState.Normal;
            FormBorderStyle = FormBorderStyle.None;
            Bounds = System.Windows.Forms.Screen.FromControl(this).Bounds;
        }
        else
        {
            FormBorderStyle = FormBorderStyle.Sizable;
            Bounds = restore;
        }
        full = !full;
    }
    void Prepare()
    {
        InitGL();
        SceneLists();
        Reset();
        ready = true;
    }
    protected override void OnShown(EventArgs e)
    {
        base.OnShown(e);
        Prepare();
        clock.Start();
        timer.Start();
    }
    protected override void OnPaint(PaintEventArgs e)
    {
        if (ready)
            Frame();
    }
    void Frame()
    {
        double t = clock.Elapsed.TotalSeconds;
        if (WindowState == FormWindowState.Minimized)
        {
            last = t;
            return;
        }
        acc += Math.Min(.1, t - last);
        last = t;
        while (acc >= 1.0 / 120)
        {
            TickSim(1f / 120);
            acc -= 1.0 / 120;
        }
        Render();
        if (capture)
        {
            capture = false;
            string dir = Path.Combine(root, "screenshots");
            Directory.CreateDirectory(dir);
            SaveFrame(Path.Combine(dir, DateTime.Now.ToString("yyyyMMdd_HHmmss_fff") + ".png"));
        }
        SwapBuffers(dc);
    }
    void Snap(string name)
    {
        dirty = true;
        Render();
        int error = glGetError();
        if (error != 0)
            throw new Exception("OpenGL error " + error);
        SaveFrame(Path.Combine(root, name + ".png"));
        SwapBuffers(dc);
    }
    void Check()
    {
        Prepare();
        root = Path.Combine(root, "verification");
        Directory.CreateDirectory(root);
        using (var log = new StreamWriter(Path.Combine(root, "check.log")))
        {
            log.WriteLine(Marshal.PtrToStringAnsi(glGetString(7937)) + " " + W + " x " + H);
            Snap("start");
            auto = true;
            for (int i = 0; i < 120 * 60 && !finish; i++)
            {
                int old = stage;
                TickSim(1f / 120);
                if (old != stage)
                    log.WriteLine("marker " + stage + " t=" + elapsed + " collisions=" + bumps);
                if (i == 120 * 7)
                    Snap("orbit");
                if (i == 120 * 4)
                {
                    view = 1;
                    Snap("chase");
                    view = 0;
                }
                if (i == 120 * 9)
                {
                    view = 2;
                    Snap("bow");
                    view = 0;
                }
            }
            if (!finish)
                throw new Exception("Route not complete, stage " + stage + " " + pos.x + " " + pos.z);
            for (int i = 0; i < 360; i++)
                TickSim(1f / 120);
            Snap("night");
            hide = true;
            Snap("photo");
            Reset();
            Press(Keys.W);
            for (int i = 0; i < 125; i++)
                TickSim(1f / 120);
            if (speed < 1 || pos.z >= 11.7f)
                throw new Exception("Throttle");
            Press(Keys.Space);
            float t = time;
            TickSim(.1f);
            if (time != t)
                throw new Exception("Pause");
            Snap("pause");
            Reset();
            if (stage != 0 || finish || elapsed > 0)
                throw new Exception("Reset");
            pos = new V(-1, 0, 6.85f);
            yaw = 0;
            speed = 3;
            TickSim(.1f);
            if ((pos - Center).Len() < 6.819f || bumps == 0)
                throw new Exception("Coast");
            Reset();
            Press(Keys.C);
            if (view != 1)
                throw new Exception("Camera");
            Press(Keys.T);
            Press(Keys.A);
            if (auto)
                throw new Exception("Override");
            Reset();
            var watch = Stopwatch.StartNew();
            for (int i = 0; i < 45; i++)
            {
                TickSim(.016f);
                Render();
                SwapBuffers(dc);
            }
            log.WriteLine("45 frames: " + watch.ElapsedMilliseconds + " ms");
            // 36 bearings x 3 radii x 5 possible next markers.
            int passed = 0;
            for (int a = 0; a < 36; a++)
                for (int r = 0; r < 3; r++)
                    for (int s = 0; s < 5; s++)
                    {
                        Reset();
                        pos = Center + Dir(a * TAU / 36) * (7 + r * 5);
                        stage = s;
                        yaw = a * 1.43f;
                        auto = true;
                        for (int j = 0; j < 120 * 26 && stage == s; j++)
                            TickSim(1f / 120);
                        if (stage == s)
                            throw new Exception("Autopilot stalled at " + a + " " + r + " " + s);
                        passed++;
                    }
            log.WriteLine("Autopilot approaches passed: " + passed + "/540");
            log.WriteLine("PASS");
        }
    }
    [STAThread]
    static int Main(string[] args)
    {
        SetProcessDPIAware();
        Application.EnableVisualStyles();
        Application.SetUnhandledExceptionMode(UnhandledExceptionMode.ThrowException);
        bool test = args.Length > 0 && args[0] == "--test";
        try
        {
            using (var b = new Bay())
            {
                try
                {
                    if (test)
                        b.Check();
                    else
                        Application.Run(b);
                }
                finally
                {
                    b.timer.Dispose();
                    if (b.panel != null)
                        b.panel.Dispose();
                    foreach (var f in b.fonts.Values)
                        f.Dispose();
                    b.CloseGL();
                }
            }
            return 0;
        }
        catch (Exception e)
        {
            if (test)
                File.WriteAllText(Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "error.log"),
                                  e.ToString());
            else
                MessageBox.Show(e.Message, "暮湾航标");
            return 1;
        }
    }
}
