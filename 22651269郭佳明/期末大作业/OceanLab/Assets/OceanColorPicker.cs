using System;
using UnityEngine;

public sealed class OceanColorPicker : IDisposable
{
    const int FieldWidth = 112;
    const int FieldHeight = 64;
    readonly Color32[] fieldPixels = new Color32[FieldWidth * FieldHeight];
    Texture2D field;
    Texture2D hueStrip;
    float displayedHue = -1;
    float hue = .10f;
    float saturation;
    float value = 1f;

    public Color ColorSrgb => Color.HSVToRGB(hue, saturation, value);
    public Color ColorLinear => ColorSrgb.linear;

    public void SetColor(Color srgb)
    {
        Color.RGBToHSV(srgb, out float newHue, out saturation, out value);
        if (saturation > .001f) hue = newHue;
    }

    public void Draw(Color[] swatches)
    {
        DrawSwatches(swatches);
        Rect sv = GUILayoutUtility.GetRect(110, 83, GUILayout.ExpandWidth(true));
        if (ReadPointer(sv, out Vector2 point))
        {
            saturation = point.x;
            value = 1 - point.y;
        }

        Rect hueArea = GUILayoutUtility.GetRect(110, 15, GUILayout.ExpandWidth(true));
        if (ReadPointer(hueArea, out point)) hue = Mathf.Min(.9999f, point.x);

        if (Event.current.type == EventType.Repaint)
        {
            EnsureTextures();
            GUI.DrawTexture(sv, field, ScaleMode.StretchToFill);
            GUI.DrawTexture(hueArea, hueStrip, ScaleMode.StretchToFill);
            float x = Mathf.Lerp(sv.xMin + 3, sv.xMax - 3, saturation);
            float y = Mathf.Lerp(sv.yMax - 3, sv.yMin + 3, value);
            Frame(new Rect(x - 4, y - 4, 8, 8));
            float sliderX = Mathf.Lerp(hueArea.xMin + 3, hueArea.xMax - 3, hue);
            Frame(new Rect(sliderX - 3, hueArea.yMin, 6, hueArea.height));
        }

        GUILayout.BeginHorizontal();
        var preview = GUILayoutUtility.GetRect(24, 19, GUILayout.ExpandWidth(false));
        if (Event.current.type == EventType.Repaint) Fill(preview, ColorSrgb);
        GUILayout.Label("#" + ColorUtility.ToHtmlStringRGB(ColorSrgb));
        if (GUILayout.Button("Reset", GUILayout.Width(62))) SetColor(Color.white);
        GUILayout.EndHorizontal();
    }

    void DrawSwatches(Color[] colors)
    {
        GUILayout.BeginHorizontal();
        foreach (Color color in colors)
        {
            Rect rect = GUILayoutUtility.GetRect(19, 20, GUILayout.ExpandWidth(true));
            if (GUI.Button(rect, new GUIContent("", "#" + ColorUtility.ToHtmlStringRGB(color)), GUIStyle.none))
                SetColor(color);
            if (Event.current.type == EventType.Repaint)
            {
                Fill(rect, new Color(.10f, .12f, .16f));
                Fill(new Rect(rect.x + 1, rect.y + 1, rect.width - 2, rect.height - 2), color);
            }
        }
        GUILayout.EndHorizontal();
    }

    static bool ReadPointer(Rect rect, out Vector2 position)
    {
        int control = GUIUtility.GetControlID(FocusType.Passive, rect);
        Event input = Event.current;
        position = Vector2.zero;
        switch (input.GetTypeForControl(control))
        {
            case EventType.MouseDown when input.button == 0 && rect.Contains(input.mousePosition):
                GUIUtility.hotControl = control;
                break;
            case EventType.MouseDrag when GUIUtility.hotControl == control:
                break;
            case EventType.MouseUp when GUIUtility.hotControl == control:
                GUIUtility.hotControl = 0;
                break;
            default:
                return false;
        }
        position = new Vector2(Mathf.Clamp01((input.mousePosition.x - rect.x) / rect.width),
                               Mathf.Clamp01((input.mousePosition.y - rect.y) / rect.height));
        input.Use();
        GUI.changed = true;
        return true;
    }

    void EnsureTextures()
    {
        if (hueStrip == null)
        {
            hueStrip = CreateTexture(256, 1);
            var colors = new Color32[256];
            for (int x = 0; x < colors.Length; x++) colors[x] = Color.HSVToRGB(x / 256f, 1, 1);
            hueStrip.SetPixels32(colors);
            hueStrip.Apply(false, true);
        }

        if (field == null) field = CreateTexture(FieldWidth, FieldHeight);
        if (Mathf.Approximately(displayedHue, hue)) return;
        for (int y = 0; y < FieldHeight; y++)
        for (int x = 0; x < FieldWidth; x++)
            fieldPixels[y * FieldWidth + x] = Color.HSVToRGB(hue, x / (FieldWidth - 1f), y / (FieldHeight - 1f));
        field.SetPixels32(fieldPixels);
        field.Apply(false, false);
        displayedHue = hue;
    }

    static Texture2D CreateTexture(int width, int height)
    {
        return new Texture2D(width, height, TextureFormat.RGBA32, false)
        {
            wrapMode = TextureWrapMode.Clamp,
            filterMode = FilterMode.Bilinear,
        };
    }

    static void Frame(Rect rect)
    {
        Fill(new Rect(rect.x - 1, rect.y - 1, rect.width + 2, 2), Color.black);
        Fill(new Rect(rect.x - 1, rect.yMax - 1, rect.width + 2, 2), Color.black);
        Fill(new Rect(rect.x - 1, rect.y, 2, rect.height), Color.black);
        Fill(new Rect(rect.xMax - 1, rect.y, 2, rect.height), Color.black);
        Fill(new Rect(rect.x, rect.y, rect.width, 1), Color.white);
        Fill(new Rect(rect.x, rect.yMax - 1, rect.width, 1), Color.white);
        Fill(new Rect(rect.x, rect.y, 1, rect.height), Color.white);
        Fill(new Rect(rect.xMax - 1, rect.y, 1, rect.height), Color.white);
    }

    static void Fill(Rect rect, Color color)
    {
        Color previous = GUI.color;
        GUI.color = color;
        GUI.DrawTexture(rect, Texture2D.whiteTexture);
        GUI.color = previous;
    }

    public void Dispose()
    {
        if (field != null) UnityEngine.Object.Destroy(field);
        if (hueStrip != null) UnityEngine.Object.Destroy(hueStrip);
    }
}
