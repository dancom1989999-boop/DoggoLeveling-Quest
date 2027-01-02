// Made by tools/skins.py from the PC mod
static float Wave(float v);
static float Turn(float v);
static float Edge(float v);
static Col Carbon(float x, float y);
static float Dot(float x, float y);
static float Hash(float x, float y);
static float Cloud(float x, float y, float size);
static Col Blend(Col a, Col b, float t);
static Col Mix(int a, int b, float t);
static Col Over(Col under, int b, float t);
static Col Hue(float h, float s, float v);
static float Rep(float v);
static float Abs(float v);
static float Min(float a, float b);
static P3 Points(float x, float y, float n);
static float Seed(float x, float y, float n);
static float Crack(float x, float y, float n);
static float Cell(float x, float y, float n);
static float Scale(float x, float y, float n);
static float Check(float x, float y, float n);
static float Hex(float x, float y);
static float HexEdge(float a, float b, float tall);
static P2 Spot(float x, float y, float n);
static float Middle(float x, float y, float n);
static float Flower(float x, float y, float n);
static float Heart(float x, float y, float n);
static float Wire(float x, float y, float n);
static float Brick(float x, float y);
static Col Wrap(float x, float y, int dark, int light);
static Col Braid(float x, float y, int dark, int light);
static float Wave(float v) { return 0.5f + 0.5f * mSin(v * 3.14159265f * 2.f); }
static float Turn(float v) { return mSin(v * 3.14159265f * 2.f); }
static float Edge(float v) { return mClamp01(v * 8.f + 0.5f); }
static Col Carbon(float x, float y) { return Lerp(Rgb(0x15171A), Rgb(0x3A3F46), ((int)(x * 16.f) + (int)(y * 16.f)) % 2 == 0 ? mRepeat(x * 16.f, 1.f) : mRepeat(y * 16.f, 1.f)); }
static float Dot(float x, float y) {
            float row = mFloor(y * 6.f), a = mRepeat(x * 6.f + mRepeat(row, 2.f) * 0.5f, 1.f) - 0.5f, b = mRepeat(y * 6.f, 1.f) - 0.5f;
            return mSqrt(a * a + b * b);
        }
static float Hash(float x, float y) { return mRepeat(mSin(x * 1271.7f + y * 3117.3f) * 43758.5f, 1.f); }
static float Cloud(float x, float y, float size) {
            float a = mPerlinNoise(x * size + 10.f, y * size + 10.f), b = mPerlinNoise((x - 1.f) * size + 10.f, y * size + 10.f);
            float c = mPerlinNoise(x * size + 10.f, (y - 1.f) * size + 10.f), d = mPerlinNoise((x - 1.f) * size + 10.f, (y - 1.f) * size + 10.f);
            return mLerp(mLerp(a, b, x), mLerp(c, d, x), y);
        }
static Col Blend(Col a, Col b, float t) { return Lerp(a, b, t); }
static Col Mix(int a, int b, float t) { return Lerp(Rgb(a), Rgb(b), t); }
static Col Over(Col under, int b, float t) { return Lerp(under, Rgb(b), t); }
static Col Hue(float h, float s, float v) { return Hsv(Rep(h), s, v); }
static float Rep(float v) { return mRepeat(v, 1.f); }
static float Abs(float v) { return mAbs(v); }
static float Min(float a, float b) { return mMin(a, b); }
static P3 Points(float x, float y, float n) {
            float px = x * n, py = y * n, one = 9.f, two = 9.f, number = 0.f;
            int count = mRoundToInt(n), cx = mFloorToInt(px), cy = mFloorToInt(py);
            for (int i = cx - 1; i <= cx + 1; i++)
                for (int j = cy - 1; j <= cy + 1; j++)
                {
                    int a = (i + count) % count, b = (j + count) % count;       
                    float dx = i + 0.15f + 0.7f * Hash(a * 0.13f + 0.1f, b * 0.17f + 0.2f) - px, dy = j + 0.15f + 0.7f * Hash(a * 0.19f + 0.3f, b * 0.11f + 0.4f) - py;
                    float d = mSqrt(dx * dx + dy * dy);
                    if (d < one) { two = one; one = d; number = Hash(a * 0.23f + 0.5f, b * 0.29f + 0.6f); }
                    else if (d < two) two = d;
                }
            return (P3){ one, two, number };
        }
static float Seed(float x, float y, float n) { return Points(x, y, n).x; }
static float Crack(float x, float y, float n) { P3 p = Points(x, y, n); return p.y - p.x; }
static float Cell(float x, float y, float n) { return Points(x, y, n).z; }
static float Scale(float x, float y, float n) {
            float row = mFloor(y * n);
            for (int k = 1; k >= 0; k--)
            {
                float dx = Rep(x * n + mRepeat(row - k, 2.f) * 0.5f) - 0.5f, dy = (Rep(y * n) + k - 0.5f) * 0.8f, d = mSqrt(dx * dx + dy * dy);
                if (d < 0.62f) return mClamp01(1.15f - d * 1.7f);
            }
            return 0.f;
        }
static float Check(float x, float y, float n) { return ((int)(x * n) + (int)(y * n)) % 2; }
static float Hex(float x, float y) {
            const float tall = 1.7320508f;
            float a = x * 6.f, b = y * 4.f * tall;
            return mMax(HexEdge(a, b / tall, tall), HexEdge(a + 0.5f, b / tall + 0.5f, tall));
        }
static float HexEdge(float a, float b, float tall) {
            float px = mAbs(Rep(a) - 0.5f), py = mAbs(Rep(b) - 0.5f) * tall;
            return 0.5f - mMax(px, px * 0.5f + py * 0.8660254f);
        }
static P2 Spot(float x, float y, float n) { return (P2){ Rep(x * n + mRepeat(mFloor(y * n), 2.f) * 0.5f) - 0.5f, Rep(y * n) - 0.5f }; }
static float Middle(float x, float y, float n) { return Len(Spot(x, y, n)); }
static float Flower(float x, float y, float n) { P2 p = Spot(x, y, n); return 0.24f + 0.12f * mAbs(mCos(2.5f * mAtan2(p.y, p.x))) - Len(p); }
static float Heart(float x, float y, float n) {
            P2 p = Times(Spot(x, y, n), 3.2f);
            p.y += 0.15f;
            float k = p.x * p.x + p.y * p.y - 1.f;
            return p.x * p.x * p.y * p.y * p.y - k * k * k;
        }
static float Wire(float x, float y, float n) {
            float cx = mFloor(x * n), cy = mFloor(y * n), h = Hash(cx * 0.13f + 0.1f, cy * 0.17f + 0.2f), a = Rep(x * n) - 0.5f, b = Rep(y * n) - 0.5f;
            float line = h < 0.45f ? mAbs(a) : h < 0.9f ? mAbs(b) : 9.f, pad = h > 0.7f ? mAbs(mSqrt(a * a + b * b) - 0.2f) : 9.f;
            return 1.3f - mMin(line, pad) * 14.f;
        }
static float Brick(float x, float y) {
            float a = Rep(x * 4.f + mRepeat(mFloor(y * 8.f), 2.f) * 0.5f), b = Rep(y * 8.f);
            return mMin(mMin(a, 1.f - a) * 2.f, mMin(b, 1.f - b));
        }
static Col Wrap(float x, float y, int dark, int light) {
            float t = Rep((x + y) * 4.f);
            return Lerp(Dim(Rgb(dark)), Mix(dark, light, mSin(t * 3.14159265f)), mMin(t, 1.f - t) * 10.f);
        }
static Col Braid(float x, float y, int dark, int light) {
            float u = Rep(x * 4.f), t = Rep(y * 6.f + ((int)(x * 4.f) % 2 == 0 ? u : -u));
            return Mix(dark, light, mSin(t * 3.14159265f) * mSqrt(mMax(0.f, mSin(u * 3.14159265f))));
        }
static Col paint_8(float x, float y) { return Lerp(C3(0.75f, 0.48f, 0.08f), C3(1.f, 0.9f, 0.5f), Wave(x * 1.f + y * 4.f)); }
static Col paint_9(float x, float y) { float v = Cloud(x, y, 6.f); return v > 0.52f ? Lerp(C3(1.f, 0.25f, 0.f), C3(1.f, 0.85f, 0.2f), (v - 0.52f) * 5.f) : C3(0.12f, 0.05f, 0.04f); }
static Col paint_10(float x, float y) { return Lerp(C3(0.35f, 0.7f, 0.95f), C3(1.f, 1.f, 1.f), mAbs(Cloud(x, y, 9.f) - 0.5f) < 0.04f ? 1.f : Cloud(x, y, 4.f) * 0.6f); }
static Col paint_11(float x, float y) { return Hash(x, y) > 0.985f ? C3(1.f, 1.f, 1.f) : Lerp(C3(0.05f, 0.03f, 0.18f), C3(0.65f, 0.2f, 0.75f), Cloud(x, y, 4.f) * 1.6f - 0.45f); }
static Col paint_12(float x, float y) { return mRepeat(x * 2.f + y * 6.f, 1.f) < 0.5f ? C3(1.f, 0.2f, 0.35f) : C3(1.f, 1.f, 1.f); }
static Col paint_13(float x, float y) { return Lerp(C3(0.05f, 0.2f, 0.05f), C3(0.6f, 1.f, 0.15f), mRound(Cloud(x, y, 7.f) * 5.f) / 4.f - 0.1f); }
static Col paint_14(float x, float y) { return mSin((y * 9.f + Cloud(x, y, 4.f) * 2.5f) * 3.14159265f * 2.f) > 0.45f ? C3(0.08f, 0.05f, 0.04f) : C3(1.f, 0.55f, 0.1f); }
static Col paint_15(float x, float y) { return Hsv(mRepeat(y * 2.f + x, 1.f), 0.8f, 1.f); }
static Col paint_16(float x, float y) { return Lerp(Rgb(0x05324F), Rgb(0x25C7D9), Wave(y * 5.f + 0.35f * Turn(x * 2.f))); }
static Col paint_17(float x, float y) { return Lerp(Rgb(0xF2F5F7), Rgb(0x1B1F26), Edge(Turn(y * 5.f + 0.3f * Turn(x * 2.f) + 0.12f * Turn(x * 5.f + y * 3.f)) - 0.35f)); }
static Col paint_18(float x, float y) { return Carbon(x, y); }
static Col paint_19(float x, float y) { return Lerp(Rgb(0xFF8AC6), C3(1.f, 1.f, 1.f), Edge(0.3f - Dot(x, y))); }
static Col paint_20(float x, float y) { return Lerp(Rgb(0x1C1430), Rgb(0xFFE94A), 1.25f - 9.f * mAbs(mRepeat(x * 2.f + 0.5f * mAbs(mRepeat(y * 4.f, 1.f) - 0.5f), 1.f) - 0.5f)); }
static Col paint_21(float x, float y) { return Lerp(Rgb(0x050A24), Rgb(0x6FD0FF), 1.4f * Wave(y + 0.12f * Turn(x * 3.f) + 0.06f * Turn(x * 7.f + y * 2.f))); }
static Col paint_22(float x, float y) { return Wrap2(x, y, 0x1B1B1E, 0x4A4A50); }
static Col paint_23(float x, float y) { return Wrap2(x, y, 0x6E0F14, 0xE0333A); }
static Col paint_24(float x, float y) { return Wrap2(x, y, 0xA9A9A3, 0xFAFAF5); }
static Col paint_25(float x, float y) { return Wrap2(x, y, 0x7A5508, 0xFFD04A); }
static Col paint_26(float x, float y) { return Wrap2(x, y, 0x0A3558, 0x2F9BE0); }
static Col paint_27(float x, float y) { return Wrap2(x, y, 0x12361B, 0x4DB35F); }
static Col paint_28(float x, float y) { return Wrap2(x, y, 0x32104F, 0xA557F0); }
static Col paint_29(float x, float y) { return Carbon(x, y); }
static Col paint_30(float x, float y) { return Hsv(y, 0.85f, 1.f); }
static Col paint_46(float x, float y) { return Mix(0x0B2A14, 0x6BE07A, Scale(x, y, 6.f)); }
static Col paint_47(float x, float y) { return Over(Mix(0x2A0606, 0xE8401F, Scale(x, y, 6.f)), 0xFFC24A, Scale(x, y, 6.f) * 1.6f - 1.05f); }
static Col paint_48(float x, float y) { return Over(Mix(0x0B4F6C, 0x36E0C8, Scale(x, y, 6.f)), 0xB06BFF, Cloud(x, y, 3.f) * 1.4f - 0.4f); }
static Col paint_49(float x, float y) { return Over(Mix(0x14100F, 0x2C211D, Cloud(x, y, 8.f)), 0xFF6A14, 1.f - Crack(x, y, 5.f) * 7.f); }
static Col paint_50(float x, float y) { return Over(Mix(0x4FA9DC, 0xBFEBFF, Cloud(x, y, 4.f)), 0xFFFFFF, 1.f - Crack(x, y, 4.f) * 9.f); }
static Col paint_51(float x, float y) { return Over(Mix(0x05030A, 0x150A24, Cloud(x, y, 6.f)), 0xB64CFF, 1.f - Crack(x, y, 5.f) * 7.f); }
static Col paint_52(float x, float y) { return Over(Hue(Cell(x, y, 5.f), 0.75f, 0.95f), 0x101010, 1.f - Crack(x, y, 5.f) * 12.f); }
static Col paint_53(float x, float y) { return Mix(0x7E828C, 0xF6F6F4, 3.f * Abs(Turn(y * 2.f + Cloud(x, y, 4.f) * 2.f))); }
static Col paint_54(float x, float y) { return Mix(0xE0B040, 0x101014, 7.f * Abs(Turn(x + y * 2.f + Cloud(x, y, 4.f) * 2.f))); }
static Col paint_55(float x, float y) { return Mix(0x0F6B45, 0x8CF0BE, 0.5f * Abs(Turn(y * 2.f + Cloud(x, y, 3.f) * 2.f)) + 0.6f * Cloud(x, y, 6.f)); }
static Col paint_56(float x, float y) { return Mix(0x3A1266, 0xD9A6FF, Cell(x, y, 6.f) * 0.7f + Crack(x, y, 6.f) * 0.6f); }
static Col paint_57(float x, float y) { return Mix(0x5E3A1B, 0xC08A4E, Wave(x * 5.f + Cloud(x, y, 2.f) * 2.5f) * 0.7f + Cloud(x, y, 24.f) * 0.3f); }
static Col paint_58(float x, float y) { return Mix(0x1E110A, 0x6B432A, Wave(x * 5.f + Cloud(x, y, 2.f) * 2.5f) * 0.7f + Cloud(x, y, 24.f) * 0.3f); }
static Col paint_59(float x, float y) { return Over(Over(Mix(0xF2F5F8, 0xF2F5F8, 0.f), 0xB4C0CC, Edge(Cloud(x, y, 4.f) - 0.5f)), 0x6E7C8C, Edge(Cloud(y, x, 5.f) - 0.62f)); }
static Col paint_60(float x, float y) { return Over(Over(Mix(0xDCC08A, 0xDCC08A, 0.f), 0xA67C48, Edge(Cloud(x, y, 4.f) - 0.5f)), 0x5E4426, Edge(Cloud(y, x, 5.f) - 0.62f)); }
static Col paint_61(float x, float y) { return Over(Over(Mix(0xFFB8D8, 0xFFB8D8, 0.f), 0xF0589C, Edge(Cloud(x, y, 4.f) - 0.5f)), 0x8C1F56, Edge(Cloud(y, x, 5.f) - 0.62f)); }
static Col paint_62(float x, float y) { return Over(Mix(0xE8B45A, 0xD08C34, Cloud(x, y, 4.f)), 0x2A1808, Edge(0.09f - Abs(Seed(x, y, 6.f) - 0.27f))); }
static Col paint_63(float x, float y) { return Over(Mix(0xF4F6F8, 0xC4CAD2, Cloud(x, y, 4.f)), 0x2A2E36, Edge(0.09f - Abs(Seed(x, y, 6.f) - 0.27f))); }
static Col paint_64(float x, float y) { return Mix(0xFFFFFF, 0x101012, Edge(Turn(y * 4.f + 0.35f * Turn(x) + 0.12f * Turn(x * 3.f + y * 2.f)))); }
static Col paint_65(float x, float y) { return Mix(0x101012, 0xFAFAFA, Check(x, y, 8.f)); }
static Col paint_66(float x, float y) { return Over(Mix(0xF9B52A, 0xD9820F, Cloud(x, y, 5.f)), 0x4A2606, Edge(0.09f - Hex(x, y))); }
static Col paint_67(float x, float y) { return Over(Mix(0xC4242E, 0x3A0A0E, 0.45f * Edge(Turn(x * 3.f)) + 0.45f * Edge(Turn(y * 3.f))), 0xF4D35E, Edge(Turn(x * 3.f + 0.25f) - 0.97f) + Edge(Turn(y * 3.f + 0.25f) - 0.97f)); }
static Col paint_68(float x, float y) { return Over(Mix(0x2E6BC0, 0x0A1C38, 0.45f * Edge(Turn(x * 3.f)) + 0.45f * Edge(Turn(y * 3.f))), 0xFFFFFF, Edge(Turn(x * 3.f + 0.25f) - 0.97f) + Edge(Turn(y * 3.f + 0.25f) - 0.97f)); }
static Col paint_69(float x, float y) { return Over(Over(Mix(0x3B2A4A, 0x5A3A5E, Cloud(x, y, 3.f)), 0xFFC0D8, Edge(Flower(x, y, 4.f))), 0xFFE27A, Edge(0.07f - Middle(x, y, 4.f))); }
static Col paint_70(float x, float y) { return Over(Over(Mix(0x3F8F35, 0x76C95A, Cloud(x, y, 5.f)), 0xFFFFFF, Edge(Flower(x, y, 4.f))), 0xFFC61A, Edge(0.1f - Middle(x, y, 4.f))); }
static Col paint_71(float x, float y) { return Over(Mix(0xFFD9E6, 0xFFC2D6, y), 0xF0265E, Edge(Heart(x, y, 4.f))); }
static Col paint_72(float x, float y) { return Blend(Rgb(0xF7F7FA), Hue(Cell(x, y, 9.f), 0.8f, 1.f), Edge(0.24f - Seed(x, y, 9.f))); }
static Col paint_73(float x, float y) { return Over(Mix(0x04140E, 0x0A2A1C, Cloud(x, y, 6.f)), 0x2BFF9A, Wire(x, y, 8.f)); }
static Col paint_74(float x, float y) { return Over(Mix(0x160406, 0x2C080C, Cloud(x, y, 6.f)), 0xFF4A3A, Wire(x, y, 8.f)); }
static Col paint_75(float x, float y) { return Over(Mix(0x0A0420, 0x2A0A4A, y), 0xFF4DF0, 1.f - 9.f * Min(Abs(Rep(x * 6.f) - 0.5f), Abs(Rep(y * 6.f) - 0.5f))); }
static Col paint_76(float x, float y) { return Over(Mix(0x04102A, 0x23F0A0, Wave(y * 2.f + 0.3f * Turn(x) + 0.12f * Turn(x * 3.f)) * 1.2f - 0.25f), 0x9A5CFF, Wave(y * 2.f + 0.3f * Turn(x) + 0.3f) - 0.45f); }
static Col paint_77(float x, float y) { return Over(Mix(0x3A1C71, 0xFF6A5A, Wave(y) * 1.3f), 0xFFD27A, Wave(y) * 3.f - 2.2f + 0.3f * Turn(x * 2.f + y)); }
static Col paint_78(float x, float y) { return Mix(0x8FD8FF, 0xFFA0DC, Cloud(x, y, 3.f) * 2.f - 0.5f); }
static Col paint_79(float x, float y) { return Hue(Rep(Cloud(x, y, 3.f) * 2.f + y), 0.65f, 0.75f); }
static Col paint_80(float x, float y) { return Mix(0x6E7680, 0xD2D8DE, Cloud(x, y * 0.05f, 40.f) * 0.5f + 0.5f * Wave(y)); }
static Col paint_81(float x, float y) { return Mix(0x7A3A1C, 0xF2A878, Wave(x + y * 2.f) * 0.8f + Cloud(x, y, 20.f) * 0.2f); }
static Col paint_82(float x, float y) { return Over(Mix(0x6A2C12, 0xC8662A, Cloud(x, y, 8.f)), 0x5C646C, Edge(Cloud(y, x, 4.f) - 0.58f)); }
static Col paint_83(float x, float y) { return Mix(0x08070C, 0x4A4460, Cell(x, y, 5.f) * 0.6f + 0.25f - Crack(x, y, 5.f) * 0.4f); }
static Col paint_84(float x, float y) { return Mix(0x03502A, 0x6CFFB4, Cell(x, y, 6.f) * 0.7f + Crack(x, y, 6.f) * 0.6f); }
static Col paint_85(float x, float y) { return Mix(0x52040F, 0xFF7088, Cell(x, y, 6.f) * 0.7f + Crack(x, y, 6.f) * 0.6f); }
static Col paint_86(float x, float y) { return Over(Mix(0x16305A, 0x5F92CC, Wave(y)), 0xFFFFFF, Edge(0.2f * Cell(x, y, 8.f) - Seed(x, y, 8.f))); }
static Col paint_87(float x, float y) { return Over(Mix(0x8A3524, 0xC05A40, Cloud(x, y, 12.f)), 0xD8D0C4, Edge(0.05f - Brick(x, y))); }
static Col paint_88(float x, float y) { return Wrap(x, y, 0x0A4644, 0x2FD0C4); }
static Col paint_89(float x, float y) { return Wrap(x, y, 0x7A3206, 0xFF8C2A); }
static Col paint_90(float x, float y) { return Wrap(x, y, 0x8C2458, 0xFF7AB8); }
static Col paint_91(float x, float y) { return Wrap(x, y, 0x5C646E, 0xDCE2E8); }
static Col paint_92(float x, float y) { return Wrap(x, y, 0x3A5C08, 0xB4F03A); }
static Col paint_93(float x, float y) { return Wrap(x, y, 0x3A2010, 0x9A6236); }
static Col paint_94(float x, float y) { return Braid(x, y, 0x101013, 0x55555E); }
static Col paint_95(float x, float y) { return Braid(x, y, 0x2E180A, 0xA66C3C); }
static Col paint_96(float x, float y) { return Braid(x, y, 0x3C060A, 0xE23A40); }
static Col paint_97(float x, float y) { return Braid(x, y, 0x08183C, 0x3C86EA); }
static Col paint_98(float x, float y) { return Mix(0x2A3012, 0xB8B060, Scale(x, y, 8.f)); }
static Col paint_99(float x, float y) { return Mix(0x050507, 0x5A5A68, Scale(x, y, 8.f)); }
static Col paint_100(float x, float y) { return Over(Mix(0x24262A, 0x34383E, y), 0xF2A81D, Edge(0.07f - Hex(x, y))); }
static Col paint_101(float x, float y) { return Over(Mix(0x14100F, 0x2C211D, Cloud(x, y, 8.f)), 0xFF6A14, 1.f - Crack(x, y, 6.f) * 7.f); }
static Col paint_102(float x, float y) { return Mix(0x7E828C, 0xF6F6F4, 3.f * Abs(Turn(y * 2.f + Cloud(x, y, 4.f) * 2.f))); }
static Col paint_103(float x, float y) { return Mix(0x5E3A1B, 0xC08A4E, Wave(x * 5.f + Cloud(x, y, 2.f) * 2.5f) * 0.7f + Cloud(x, y, 24.f) * 0.3f); }
static Col paint_104(float x, float y) { return Over(Mix(0xE8B45A, 0xD08C34, Cloud(x, y, 4.f)), 0x2A1808, Edge(0.09f - Abs(Seed(x, y, 6.f) - 0.27f))); }
static Col paint_105(float x, float y) { return Mix(0x101012, 0xFAFAFA, Check(x, y, 8.f)); }
static Col paint_106(float x, float y) { return Over(Mix(0x04140E, 0x0A2A1C, Cloud(x, y, 6.f)), 0x2BFF9A, Wire(x, y, 8.f)); }
static Col paint_107(float x, float y) { return Over(Over(Mix(0x3B2A4A, 0x5A3A5E, Cloud(x, y, 3.f)), 0xFFC0D8, Edge(Flower(x, y, 4.f))), 0xFFE27A, Edge(0.07f - Middle(x, y, 4.f))); }
const Skin skins[] = {
    { "grip_armoured", "Armoured grip", 1, 7, 0, 11, 0, 0, 0 },
    { "grip_female", "Female Titan grip", 1, 10, 0, 12, 0, 0, 0 },
    { "grip_warhammer", "Warhammer grip", 1, 11, 0, 16, 0, 0, 0 },
    { "diamond", "Diamond", 0, 2, 0, 2, 0, 0, 0 },
    { "fire", "Fire", 0, 3, 0, 7, 0, 0, 0 },
    { "checker", "Checkerplate", 0, 4, 0, 8, 0, 0, 0 },
    { "triangle", "Triangle", 0, 5, 0, 9, 0, 0, 0 },
    { "camo", "Camo", 0, 6, 0, 10, 0, 0, 0 },
    { "gold", "Gold", 0, 0, 0, -1, 0xFFC233, paint_8, 0 },
    { "lava", "Lava", 0, 0, 0, -1, 0xFF4D0D, paint_9, 0 },
    { "ice", "Ice", 0, 0, 0, -1, 0x99E0FF, paint_10, 0 },
    { "galaxy", "Galaxy", 0, 0, 0, -1, 0x592699, paint_11, 0 },
    { "candy", "Candy stripes", 0, 0, 0, -1, 0xFF5980, paint_12, 0 },
    { "toxic", "Toxic", 0, 0, 0, -1, 0x73FF26, paint_13, 0 },
    { "tiger", "Tiger", 0, 0, 0, -1, 0xFF8C1A, paint_14, 0 },
    { "rainbow", "Rainbow", 0, 0, 0, -1, 0xFF66E6, paint_15, 0 },
    { "sea", "Deep sea", 0, 0, 0, -1, 0x25C7D9, paint_16, 0 },
    { "snowtiger", "Snow tiger", 0, 0, 0, -1, 0xE8ECF0, paint_17, 0 },
    { "carbon", "Carbon", 0, 0, 0, -1, 0x2A2E34, paint_18, 0 },
    { "bubblegum", "Bubblegum", 0, 0, 0, -1, 0xFF8AC6, paint_19, 0 },
    { "storm", "Thunderstorm", 0, 0, 0, -1, 0x4A3A80, paint_20, 0 },
    { "blueflame", "Blue flame", 0, 0, 0, -1, 0x2FA8FF, paint_21, 0 },
    { "wrap_black", "Black wrap", 1, 0, 0, -1, 0, paint_22, 0 },
    { "wrap_red", "Red wrap", 1, 0, 0, -1, 0, paint_23, 0 },
    { "wrap_white", "White wrap", 1, 0, 0, -1, 0, paint_24, 0 },
    { "wrap_gold", "Gold wrap", 1, 0, 0, -1, 0, paint_25, 0 },
    { "wrap_ocean", "Ocean wrap", 1, 0, 0, -1, 0, paint_26, 0 },
    { "wrap_forest", "Forest wrap", 1, 0, 0, -1, 0, paint_27, 0 },
    { "wrap_violet", "Violet wrap", 1, 0, 0, -1, 0, paint_28, 0 },
    { "grip_carbon", "Carbon grip", 1, 0, 0, -1, 0, paint_29, 0 },
    { "grip_rainbow", "Rainbow grip", 1, 0, 0, -1, 0, paint_30, 0 },
    { "named_1", "FULCRUM", 0, 0, 1, -1, 0, 0, 0 },
    { "named_2", "MHW", 0, 0, 2, -1, 0, 0, 0 },
    { "named_3", "XEFJORD", 0, 0, 3, -1, 0, 0, 0 },
    { "named_4", "DYLAN", 0, 0, 4, -1, 0, 0, 0 },
    { "named_5", "PERK", 0, 0, 5, -1, 0, 0, 0 },
    { "named_6", "SLOTH", 0, 0, 6, -1, 0, 0, 0 },
    { "named_7", "-JUNDER-", 0, 0, 7, -1, 0, 0, 0 },
    { "named_8", "HEYCHIZ", 0, 0, 8, -1, 0, 0, 0 },
    { "named_9", "DARKSEID", 0, 0, 9, -1, 0, 0, 0 },
    { "named_10", "VENGEFUL", 0, 0, 10, -1, 0, 0, 0 },
    { "named_11", "FYRE", 0, 0, 11, -1, 0, 0, 0 },
    { "named_12", "PINE", 0, 0, 12, -1, 0, 0, 0 },
    { "named_13", "SKELETOR", 0, 0, 13, -1, 0, 0, 0 },
    { "named_14", "NOTNSFP", 0, 0, 14, -1, 0, 0, 0 },
    { "named_15", "ASTA", 0, 0, 15, -1, 0, 0, 0 },
    { "dragon_green", "Dragon scales", 0, 0, 0, -1, 0x3FA34D, paint_46, 0 },
    { "dragon_red", "Fire dragon", 0, 0, 0, -1, 0xD4381F, paint_47, 0 },
    { "mermaid", "Mermaid", 0, 0, 0, -1, 0x2FC6C0, paint_48, 0 },
    { "magma", "Magma cracks", 0, 0, 0, -1, 0xFF5A14, paint_49, 0 },
    { "icecrack", "Frozen lake", 0, 0, 0, -1, 0xA8E4FF, paint_50, 0 },
    { "void", "Void cracks", 0, 0, 0, -1, 0x8A2BE2, paint_51, 0 },
    { "glass", "Stained glass", 0, 0, 0, -1, 0x5AA0E0, paint_52, 0 },
    { "marble_white", "White marble", 0, 0, 0, -1, 0xE6E6E8, paint_53, 0 },
    { "marble_black", "Black marble", 0, 0, 0, -1, 0x2A2A30, paint_54, 0 },
    { "jade", "Jade", 0, 0, 0, -1, 0x2FAF7A, paint_55, 0 },
    { "amethyst", "Amethyst", 0, 0, 0, -1, 0x9A4FE0, paint_56, 0 },
    { "oak", "Oak", 0, 0, 0, -1, 0x9C6B3A, paint_57, 0 },
    { "darkwood", "Dark wood", 0, 0, 0, -1, 0x4A2E1C, paint_58, 0 },
    { "camo_arctic", "Arctic camo", 0, 0, 0, -1, 0xD6DEE6, paint_59, 0 },
    { "camo_desert", "Desert camo", 0, 0, 0, -1, 0xC8A66E, paint_60, 0 },
    { "camo_pink", "Pink camo", 0, 0, 0, -1, 0xF07AB0, paint_61, 0 },
    { "leopard", "Leopard", 0, 0, 0, -1, 0xD99A3C, paint_62, 0 },
    { "snowleopard", "Snow leopard", 0, 0, 0, -1, 0xD8DCE2, paint_63, 0 },
    { "zebra", "Zebra", 0, 0, 0, -1, 0xFFFFFF, paint_64, 0 },
    { "racing", "Racing", 0, 0, 0, -1, 0xFFFFFF, paint_65, 0 },
    { "honey", "Honeycomb", 0, 0, 0, -1, 0xF2A81D, paint_66, 0 },
    { "plaid_red", "Red plaid", 0, 0, 0, -1, 0xB3202A, paint_67, 0 },
    { "plaid_blue", "Blue plaid", 0, 0, 0, -1, 0x24569C, paint_68, 0 },
    { "blossom", "Cherry blossom", 0, 0, 0, -1, 0xF7A8C4, paint_69, 0 },
    { "daisy", "Daisies", 0, 0, 0, -1, 0x6CC04A, paint_70, 0 },
    { "hearts", "Hearts", 0, 0, 0, -1, 0xFF5C8A, paint_71, 0 },
    { "confetti", "Confetti", 0, 0, 0, -1, 0xFFFFFF, paint_72, 0 },
    { "circuit", "Circuit", 0, 0, 0, -1, 0x19D37A, paint_73, 0 },
    { "circuit_red", "Overload", 0, 0, 0, -1, 0xFF3B3B, paint_74, 0 },
    { "grid", "Neon grid", 0, 0, 0, -1, 0xFF3DF0, paint_75, 0 },
    { "aurora", "Aurora", 0, 0, 0, -1, 0x3CF0B0, paint_76, 0 },
    { "sunset", "Sunset", 0, 0, 0, -1, 0xFF7A4D, paint_77, 0 },
    { "cotton", "Cotton candy", 0, 0, 0, -1, 0xFFA8E0, paint_78, 0 },
    { "oil", "Oil slick", 0, 0, 0, -1, 0x7A5CC0, paint_79, 0 },
    { "steel", "Brushed steel", 0, 0, 0, -1, 0x9AA2AC, paint_80, 0 },
    { "copper", "Copper", 0, 0, 0, -1, 0xC87545, paint_81, 0 },
    { "rust", "Rust", 0, 0, 0, -1, 0xA04A1E, paint_82, 0 },
    { "obsidian", "Obsidian", 0, 0, 0, -1, 0x24202E, paint_83, 0 },
    { "emerald", "Emerald", 0, 0, 0, -1, 0x12B866, paint_84, 0 },
    { "ruby", "Ruby", 0, 0, 0, -1, 0xD81E3C, paint_85, 0 },
    { "snowfall", "Snowfall", 0, 0, 0, -1, 0x6FA0D0, paint_86, 0 },
    { "bricks", "Bricks", 0, 0, 0, -1, 0xA2452F, paint_87, 0 },
    { "wrap_teal", "Teal wrap", 1, 0, 0, -1, 0, paint_88, 0 },
    { "wrap_orange", "Orange wrap", 1, 0, 0, -1, 0, paint_89, 0 },
    { "wrap_pink", "Pink wrap", 1, 0, 0, -1, 0, paint_90, 0 },
    { "wrap_silver", "Silver wrap", 1, 0, 0, -1, 0, paint_91, 0 },
    { "wrap_lime", "Lime wrap", 1, 0, 0, -1, 0, paint_92, 0 },
    { "wrap_brown", "Leather wrap", 1, 0, 0, -1, 0, paint_93, 0 },
    { "braid_black", "Black braid", 1, 0, 0, -1, 0, paint_94, 0 },
    { "braid_brown", "Leather braid", 1, 0, 0, -1, 0, paint_95, 0 },
    { "braid_red", "Red braid", 1, 0, 0, -1, 0, paint_96, 0 },
    { "braid_blue", "Blue braid", 1, 0, 0, -1, 0, paint_97, 0 },
    { "grip_snake", "Snake skin", 1, 0, 0, -1, 0, paint_98, 0 },
    { "grip_dragon", "Black dragon", 1, 0, 0, -1, 0, paint_99, 0 },
    { "grip_honey", "Honeycomb grip", 1, 0, 0, -1, 0, paint_100, 0 },
    { "grip_magma", "Magma grip", 1, 0, 0, -1, 0, paint_101, 0 },
    { "grip_marble", "Marble grip", 1, 0, 0, -1, 0, paint_102, 0 },
    { "grip_oak", "Oak grip", 1, 0, 0, -1, 0, paint_103, 0 },
    { "grip_leopard", "Leopard grip", 1, 0, 0, -1, 0, paint_104, 0 },
    { "grip_racing", "Racing grip", 1, 0, 0, -1, 0, paint_105, 0 },
    { "grip_circuit", "Circuit grip", 1, 0, 0, -1, 0, paint_106, 0 },
    { "grip_blossom", "Blossom grip", 1, 0, 0, -1, 0, paint_107, 0 },
    { "fox_both", "Forest and beach fox", 0, 0, 0, -1, 0x8A8A90, 0, 1 },
    { "philosopher", "The philosopher", 0, 0, 0, -1, 0x4A3D2C, 0, 2 },
    { "million", "1,000,000", 0, 0, 0, -1, 0xD9A83A, 0, 3 },
    { "cat", "Santa cat", 0, 0, 0, -1, 0x8E0F1E, 0, 4 },
};
