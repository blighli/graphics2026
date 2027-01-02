using System;
using System.Runtime.InteropServices;
using System.Drawing;
using System.Drawing.Imaging;
using System.Windows.Forms;

partial class Bay : Form
{
    const int TRI = 4, QUAD = 7, FAN = 6, STRIP = 5, LINES = 1, TEX = 3553, DEPTH = 2929, BLEND = 3042,
              FOG = 2912, LIGHT = 2896, LIGHT0 = 16384, MODEL = 5888, PROJ = 5889;
    [StructLayout(LayoutKind.Sequential)]
    struct Pixel
    {
        public ushort size, version;
        public uint flags;
        public byte type, bits, r, rs, g, gs, b, bs, a, aa, ac, ar, ag, ab, al, depth, stencil, aux, layer,
            reserved;
        public uint layerMask, visibleMask, damageMask;
    }
    IntPtr dc, rc;
    protected override CreateParams CreateParams
    {
        get {
            var p = base.CreateParams;
            p.ClassStyle |= 0x20;
            return p;
        }
    }
    void InitGL()
    {
        dc = GetDC(Handle);
        Pixel p = new Pixel { size = (ushort)Marshal.SizeOf(typeof(Pixel)), version = 1, flags = 37, bits = 32,
                              depth = 24 };
        int pf = ChoosePixelFormat(dc, ref p);
        if (pf == 0 || !SetPixelFormat(dc, pf, ref p))
            throw new Exception("无法初始化 OpenGL 像素格式");
        rc = wglCreateContext(dc);
        if (rc == IntPtr.Zero || !wglMakeCurrent(dc, rc))
            throw new Exception("无法创建 OpenGL 上下文");
        glEnable(2977);
        glEnable(2903);
        glEnable(LIGHT0);
        glBlendFunc(770, 771);
        glDepthFunc(515);
        glLightModelfv(2899, new float[] { 0, 0, 0, 1 });
        glFogi(2917, 9729);
    }
    void CloseGL()
    {
        if (rc != IntPtr.Zero)
        {
            wglMakeCurrent(IntPtr.Zero, IntPtr.Zero);
            wglDeleteContext(rc);
        }
        if (dc != IntPtr.Zero)
            ReleaseDC(Handle, dc);
    }
    void SaveFrame(string path)
    {
        using (var bmp = new Bitmap(W, H, PixelFormat.Format32bppArgb))
        {
            var data =
                bmp.LockBits(new Rectangle(0, 0, W, H), ImageLockMode.WriteOnly, PixelFormat.Format32bppArgb);
            glReadPixels(0, 0, W, H, 32993, 5121, data.Scan0);
            bmp.UnlockBits(data);
            bmp.RotateFlip(RotateFlipType.RotateNoneFlipY);
            using (var rgb = bmp.Clone(new Rectangle(0, 0, W, H), PixelFormat.Format24bppRgb))
                rgb.Save(path, ImageFormat.Png);
        }
    }

    [DllImport("user32.dll")]
    static extern IntPtr GetDC(IntPtr a0);
    [DllImport("user32.dll")]
    static extern int ReleaseDC(IntPtr a0, IntPtr a1);
    [DllImport("user32.dll")]
    static extern bool SetProcessDPIAware();
    [DllImport("gdi32.dll")]
    static extern int ChoosePixelFormat(IntPtr a0, ref Pixel a1);
    [DllImport("gdi32.dll")]
    static extern bool SetPixelFormat(IntPtr a0, int a1, ref Pixel a2);
    [DllImport("gdi32.dll")]
    static extern bool SwapBuffers(IntPtr a0);
    [DllImport("opengl32.dll")]
    static extern IntPtr wglCreateContext(IntPtr a0);
    [DllImport("opengl32.dll")]
    static extern bool wglMakeCurrent(IntPtr a0, IntPtr a1);
    [DllImport("opengl32.dll")]
    static extern bool wglDeleteContext(IntPtr a0);
    [DllImport("opengl32.dll")]
    static extern IntPtr glGetString(int a0);
    [DllImport("opengl32.dll")]
    static extern int glGetError();
    [DllImport("opengl32.dll")]
    static extern void glReadPixels(int a0, int a1, int a2, int a3, int a4, int a5, IntPtr a6);
    [DllImport("opengl32.dll")]
    static extern void glViewport(int a0, int a1, int a2, int a3);
    [DllImport("opengl32.dll")]
    static extern void glClear(int a0);
    [DllImport("opengl32.dll")]
    static extern void glClearColor(float a0, float a1, float a2, float a3);
    [DllImport("opengl32.dll")]
    static extern void glMatrixMode(int a0);
    [DllImport("opengl32.dll")]
    static extern void glLoadIdentity();
    [DllImport("opengl32.dll")]
    static extern void glMultMatrixf(float[] a0);
    [DllImport("opengl32.dll")]
    static extern void glFrustum(double a0, double a1, double a2, double a3, double a4, double a5);
    [DllImport("opengl32.dll")]
    static extern void glOrtho(double a0, double a1, double a2, double a3, double a4, double a5);
    [DllImport("opengl32.dll")]
    static extern void glTranslatef(float a0, float a1, float a2);
    [DllImport("opengl32.dll")]
    static extern void glRotatef(float a0, float a1, float a2, float a3);
    [DllImport("opengl32.dll")]
    static extern void glScalef(float a0, float a1, float a2);
    [DllImport("opengl32.dll")]
    static extern void glPushMatrix();
    [DllImport("opengl32.dll")]
    static extern void glPopMatrix();
    [DllImport("opengl32.dll")]
    static extern void glBegin(int a0);
    [DllImport("opengl32.dll")]
    static extern void glEnd();
    [DllImport("opengl32.dll")]
    static extern void glVertex3f(float a0, float a1, float a2);
    [DllImport("opengl32.dll")]
    static extern void glNormal3f(float a0, float a1, float a2);
    [DllImport("opengl32.dll")]
    static extern void glColor4f(float a0, float a1, float a2, float a3);
    [DllImport("opengl32.dll")]
    static extern void glEnable(int a0);
    [DllImport("opengl32.dll")]
    static extern void glDisable(int a0);
    [DllImport("opengl32.dll")]
    static extern void glBlendFunc(int a0, int a1);
    [DllImport("opengl32.dll")]
    static extern void glDepthMask(byte a0);
    [DllImport("opengl32.dll")]
    static extern void glDepthFunc(int a0);
    [DllImport("opengl32.dll")]
    static extern void glFogi(int a0, int a1);
    [DllImport("opengl32.dll")]
    static extern void glFogf(int a0, float a1);
    [DllImport("opengl32.dll")]
    static extern void glFogfv(int a0, float[] a1);
    [DllImport("opengl32.dll")]
    static extern void glLightfv(int a0, int a1, float[] a2);
    [DllImport("opengl32.dll")]
    static extern void glLightModelfv(int a0, float[] a1);
    [DllImport("opengl32.dll")]
    static extern void glNewList(int a0, int a1);
    [DllImport("opengl32.dll")]
    static extern void glEndList();
    [DllImport("opengl32.dll")]
    static extern void glCallList(int a0);
    [DllImport("opengl32.dll")]
    static extern void glTexCoord2f(float a0, float a1);
    [DllImport("opengl32.dll")]
    static extern void glBindTexture(int a0, int a1);
    [DllImport("opengl32.dll")]
    static extern void glTexParameteri(int a0, int a1, int a2);
    [DllImport("opengl32.dll")]
    static extern void glTexImage2D(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7, IntPtr a8);
    [DllImport("opengl32.dll")]
    static extern void glInterleavedArrays(int a0, int a1, float[] a2);
    [DllImport("opengl32.dll")]
    static extern void glDrawArrays(int a0, int a1, int a2);
    [DllImport("opengl32.dll")]
    static extern void glDisableClientState(int a0);
    [DllImport("opengl32.dll")]
    static extern void glLineWidth(float a0);
}
