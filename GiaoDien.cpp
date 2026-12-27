#ifndef CHE_DO_CONSOLE

// Trên Windows phải nạp <windows.h> với WIN32_LEAN_AND_MEAN TRƯỚC "using namespace std;"
// để tránh xung đột giữa typedef byte trong <rpcndr.h> và std::byte của C++17.
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "GiaoDien.h"
#include "Utils.h"
#include "Loi.h"

#include <SFML/Graphics.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <exception>
#include <fstream>
#include <iostream>
#include <streambuf>

#ifdef __APPLE__
#include <ApplicationServices/ApplicationServices.h>
#include <objc/message.h>
#include <objc/runtime.h>
#endif

// Tương thích ngược cho MinGW GCC < 14 hoặc bản MSVCRT (ví dụ MinGW GCC 12.1.0 trên Windows)
// khi liên kết với thư viện tĩnh SFML 3.1.0
#if defined(__MINGW32__) && (__GNUC__ < 14)
extern "C" void __cxa_call_terminate(void *) noexcept
{
    std::terminate();
}
#endif

#if defined(__MINGW32__) && !defined(_UCRT)
extern "C"
{
    FILE *__cdecl __acrt_iob_func(unsigned ix)
    {
        return &(__iob_func()[ix]);
    }
    FILE *(__cdecl *__imp___acrt_iob_func)(unsigned) = __acrt_iob_func;
}
#endif

#if SFML_VERSION_MAJOR >= 3
#define SFML_3 1
#include <optional>
#else
#define SFML_3 0
#endif

using namespace std;

namespace
{
// ============================================================
// 0. HẰNG SỐ BỐ CỤC
// ============================================================
const unsigned RONG = 1200;     // chiều rộng cửa sổ
const unsigned CAO = 800;       // chiều cao cửa sổ
const float CAO_THANH_TREN = 56; // thanh tiêu đề ứng dụng
const float Y_NOI_DUNG = 122;    // khung nội dung bắt đầu từ đây
const unsigned CO_CHU_NOI_DUNG = 15;
const unsigned CO_CHU_NUT = 18;
const float PI = 3.14159265f;

// ============================================================
// 1. LỚP TƯƠNG THÍCH SFML 2.x / SFML 3.x
// (hai phiên bản khác nhau ở cách tạo Text, đọc sự kiện, mở font...)
// ============================================================
#if SFML_3
typedef char32_t KyTu32;
#else
typedef sf::Uint32 KyTu32;
#endif

sf::Vector2f V(float x, float y) { return sf::Vector2f(x, y); }

bool moFont(sf::Font &font, const string &duongDan)
{
    ifstream thu(duongDan.c_str());
    if (!thu.good())
        return false;
#if SFML_3
    return font.openFromFile(duongDan);
#else
    return font.loadFromFile(duongDan);
#endif
}

sf::Text taoChu(const sf::Font &font, const sf::String &noiDung, unsigned co)
{
#if SFML_3
    return sf::Text(font, noiDung, co);
#else
    return sf::Text(noiDung, font, co);
#endif
}

float rongChu(const sf::Text &t)
{
    sf::FloatRect r = t.getLocalBounds();
#if SFML_3
    return r.position.x + r.size.x;
#else
    return r.left + r.width;
#endif
}

enum LoaiSuKien
{
    SK_KHAC, SK_DONG, SK_CHUOT_XUONG, SK_CHUOT_LEN, SK_CHUOT_DI, SK_CUON, SK_PHIM, SK_KY_TU
};

struct SuKien
{
    LoaiSuKien loai = SK_KHAC;
    float x = 0, y = 0, cuon = 0;
    bool chuotTrai = false;
    sf::Keyboard::Key phim = sf::Keyboard::Key::Unknown;
    sf::Keyboard::Scancode quet = sf::Keyboard::Scan::Unknown;
    bool ctrl = false;
    bool shift = false;
    bool alt = false;
    uint32_t kyTu = 0;
};

bool laySuKien(sf::RenderWindow &cuaSo, SuKien &sk)
{
    sk = SuKien();
    auto doiToaDo = [&](int px, int py)
    {
        sf::Vector2f p = cuaSo.mapPixelToCoords(sf::Vector2i(px, py));
        sk.x = p.x;
        sk.y = p.y;
    };
#if SFML_3
    std::optional<sf::Event> e = cuaSo.pollEvent();
    if (!e)
        return false;
    if (e->is<sf::Event::Closed>())
        sk.loai = SK_DONG;
    else if (const auto *m = e->getIf<sf::Event::MouseButtonPressed>())
    {
        sk.loai = SK_CHUOT_XUONG;
        doiToaDo(m->position.x, m->position.y);
        sk.chuotTrai = m->button == sf::Mouse::Button::Left;
    }
    else if (const auto *m = e->getIf<sf::Event::MouseButtonReleased>())
    {
        sk.loai = SK_CHUOT_LEN;
        doiToaDo(m->position.x, m->position.y);
        sk.chuotTrai = m->button == sf::Mouse::Button::Left;
    }
    else if (const auto *m = e->getIf<sf::Event::MouseMoved>())
    {
        sk.loai = SK_CHUOT_DI;
        doiToaDo(m->position.x, m->position.y);
    }
    else if (const auto *m = e->getIf<sf::Event::MouseWheelScrolled>())
    {
        sk.loai = SK_CUON;
        sk.cuon = m->delta;
        doiToaDo(m->position.x, m->position.y);
    }
    else if (const auto *k = e->getIf<sf::Event::KeyPressed>())
    {
        sk.loai = SK_PHIM;
        sk.phim = k->code;
        sk.quet = k->scancode;
        sk.ctrl = k->control || k->system;
        sk.shift = k->shift;
        sk.alt = k->alt;
    }
    else if (const auto *t = e->getIf<sf::Event::TextEntered>())
    {
        sk.loai = SK_KY_TU;
        sk.kyTu = (uint32_t)t->unicode;
    }
    return true;
#else
    sf::Event e;
    if (!cuaSo.pollEvent(e))
        return false;
    switch (e.type)
    {
    case sf::Event::Closed: sk.loai = SK_DONG; break;
    case sf::Event::MouseButtonPressed:
        sk.loai = SK_CHUOT_XUONG;
        doiToaDo(e.mouseButton.x, e.mouseButton.y);
        sk.chuotTrai = e.mouseButton.button == sf::Mouse::Left;
        break;
    case sf::Event::MouseButtonReleased:
        sk.loai = SK_CHUOT_LEN;
        doiToaDo(e.mouseButton.x, e.mouseButton.y);
        sk.chuotTrai = e.mouseButton.button == sf::Mouse::Left;
        break;
    case sf::Event::MouseMoved:
        sk.loai = SK_CHUOT_DI;
        doiToaDo(e.mouseMove.x, e.mouseMove.y);
        break;
    case sf::Event::MouseWheelScrolled:
        sk.loai = SK_CUON;
        sk.cuon = e.mouseWheelScroll.delta;
        doiToaDo(e.mouseWheelScroll.x, e.mouseWheelScroll.y);
        break;
    case sf::Event::KeyPressed:
        sk.loai = SK_PHIM;
        sk.phim = e.key.code;
        sk.quet = e.key.scancode;
        sk.ctrl = e.key.control || e.key.system;
        sk.shift = e.key.shift;
        sk.alt = e.key.alt;
        break;
    case sf::Event::TextEntered:
        sk.loai = SK_KY_TU;
        sk.kyTu = (uint32_t)e.text.unicode;
        break;
    default: break;
    }
    return true;
#endif
}

// ============================================================
// 2. TIỆN ÍCH MÀU SẮC, CHUYỂN ĐỘNG, UTF-8
// ============================================================
float ngauNhien(float a, float b) { return a + (b - a) * (float)rand() / (float)RAND_MAX; }
float kep(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
float easeOut(float t) { t = kep(t, 0, 1); return 1 - (1 - t) * (1 - t) * (1 - t); }

sf::Color tronMau(sf::Color a, sf::Color b, float t)
{
    t = kep(t, 0, 1);
    return sf::Color((uint8_t)(a.r + (b.r - a.r) * t), (uint8_t)(a.g + (b.g - a.g) * t),
                     (uint8_t)(a.b + (b.b - a.b) * t), (uint8_t)(a.a + (b.a - a.a) * t));
}

sf::Color doTrong(sf::Color c, float heSo) // nhân độ trong suốt
{
    c.a = (uint8_t)kep(c.a * heSo, 0, 255);
    return c;
}

vector<uint32_t> giaiMaUTF8(const string &s)
{
    vector<uint32_t> kq;
    size_t i = 0;
    while (i < s.size())
    {
        unsigned char c = (unsigned char)s[i];
        uint32_t ma = '?';
        int soByte = 1;
        if (c < 0x80) ma = c;
        else if ((c & 0xE0) == 0xC0 && i + 1 < s.size()) { ma = ((c & 0x1F) << 6) | (s[i + 1] & 0x3F); soByte = 2; }
        else if ((c & 0xF0) == 0xE0 && i + 2 < s.size()) { ma = ((c & 0x0F) << 12) | ((s[i + 1] & 0x3F) << 6) | (s[i + 2] & 0x3F); soByte = 3; }
        else if ((c & 0xF8) == 0xF0 && i + 3 < s.size()) { ma = ((c & 0x07) << 18) | ((s[i + 1] & 0x3F) << 12) | ((s[i + 2] & 0x3F) << 6) | (s[i + 3] & 0x3F); soByte = 4; }
        kq.push_back(ma);
        i += soByte;
    }
    return kq;
}

void themUTF8(string &s, uint32_t ma)
{
    if (ma < 0x80) s += (char)ma;
    else if (ma < 0x800) { s += (char)(0xC0 | (ma >> 6)); s += (char)(0x80 | (ma & 0x3F)); }
    else if (ma < 0x10000) { s += (char)(0xE0 | (ma >> 12)); s += (char)(0x80 | ((ma >> 6) & 0x3F)); s += (char)(0x80 | (ma & 0x3F)); }
    else { s += (char)(0xF0 | (ma >> 18)); s += (char)(0x80 | ((ma >> 12) & 0x3F)); s += (char)(0x80 | ((ma >> 6) & 0x3F)); s += (char)(0x80 | (ma & 0x3F)); }
}

void xoaKyTuCuoiUTF8(string &s)
{
    while (!s.empty() && (((unsigned char)s[s.size() - 1]) & 0xC0) == 0x80)
        s.erase(s.size() - 1);
    if (!s.empty())
        s.erase(s.size() - 1);
}

bool coChua(const string &s, const char *tu) { return s.find(tu) != string::npos; }

// ============================================================
// 2B. ÁNH XẠ PHÍM VẬT LÝ -> KÝ TỰ & BỘ GÕ TIẾNG VIỆT TELEX TÍCH HỢP
// (Khắc phục triệt để lỗi SFML trên macOS bị bộ gõ hệ thống nuốt phím chữ a-z)
// ============================================================
bool dangBatCapsLock()
{
#ifdef __APPLE__
    return (CGEventSourceFlagsState(kCGEventSourceStateHIDSystemState) & kCGEventFlagMaskAlphaShift) != 0;
#elif defined(_WIN32)
    return (GetKeyState(VK_CAPITAL) & 1) != 0;
#else
    return false;
#endif
}

uint32_t phimSangKyTu(const SuKien &sk)
{
    if (sk.ctrl || sk.alt)
        return 0;

    sf::Keyboard::Key k = sk.phim;
    if (k == sf::Keyboard::Key::Unknown &&
        (int)sk.quet >= (int)sf::Keyboard::Scan::A && (int)sk.quet <= (int)sf::Keyboard::Scan::Z)
    {
        k = (sf::Keyboard::Key)((int)sf::Keyboard::Key::A + ((int)sk.quet - (int)sf::Keyboard::Scan::A));
    }

    if ((int)k >= (int)sf::Keyboard::Key::A && (int)k <= (int)sf::Keyboard::Key::Z)
    {
        bool hoa = (sk.shift != dangBatCapsLock());
        return (uint32_t)((hoa ? 'A' : 'a') + ((int)k - (int)sf::Keyboard::Key::A));
    }
    if ((int)k >= (int)sf::Keyboard::Key::Num0 && (int)k <= (int)sf::Keyboard::Key::Num9)
    {
        static const char *khiShift = ")!@#$%^&*(";
        int d = (int)k - (int)sf::Keyboard::Key::Num0;
        return (uint32_t)(sk.shift ? khiShift[d] : ('0' + d));
    }
    if ((int)k >= (int)sf::Keyboard::Key::Numpad0 && (int)k <= (int)sf::Keyboard::Key::Numpad9)
        return (uint32_t)('0' + ((int)k - (int)sf::Keyboard::Key::Numpad0));

    switch (k)
    {
    case sf::Keyboard::Key::Space:      return ' ';
    case sf::Keyboard::Key::Hyphen:     return sk.shift ? '_' : '-';
    case sf::Keyboard::Key::Equal:      return sk.shift ? '+' : '=';
    case sf::Keyboard::Key::LBracket:   return sk.shift ? '{' : '[';
    case sf::Keyboard::Key::RBracket:   return sk.shift ? '}' : ']';
    case sf::Keyboard::Key::Backslash:  return sk.shift ? '|' : '\\';
    case sf::Keyboard::Key::Semicolon:  return sk.shift ? ':' : ';';
    case sf::Keyboard::Key::Apostrophe: return sk.shift ? '"' : '\'';
    case sf::Keyboard::Key::Comma:      return sk.shift ? '<' : ',';
    case sf::Keyboard::Key::Period:     return sk.shift ? '>' : '.';
    case sf::Keyboard::Key::Slash:      return sk.shift ? '?' : '/';
    case sf::Keyboard::Key::Grave:      return sk.shift ? '~' : '`';
    case sf::Keyboard::Key::Add:        return '+';
    case sf::Keyboard::Key::Subtract:   return '-';
    case sf::Keyboard::Key::Multiply:   return '*';
    case sf::Keyboard::Key::Divide:     return '/';
    default:                            return 0;
    }
}

// Bảng 12 nguyên âm tiếng Việt x 6 thanh (ngang, sắc, huyền, hỏi, ngã, nặng)
static const uint32_t BANG_NGUYEN_AM_THUONG[12][6] = {
    {U'a',  U'á', U'à', U'ả', U'ã', U'ạ'}, // 0: a
    {U'ă',  U'ắ', U'ằ', U'ẳ', U'ẵ', U'ặ'}, // 1: ă
    {U'â',  U'ấ', U'ầ', U'ẩ', U'ẫ', U'ậ'}, // 2: â
    {U'e',  U'é', U'è', U'ẻ', U'ẽ', U'ẹ'}, // 3: e
    {U'ê',  U'ế', U'ề', U'ể', U'ễ', U'ệ'}, // 4: ê
    {U'i',  U'í', U'ì', U'ỉ', U'ĩ', U'ị'}, // 5: i
    {U'o',  U'ó', U'ò', U'ỏ', U'õ', U'ọ'}, // 6: o
    {U'ô',  U'ố', U'ồ', U'ổ', U'ỗ', U'ộ'}, // 7: ô
    {U'ơ',  U'ớ', U'ờ', U'ở', U'ỡ', U'ợ'}, // 8: ơ
    {U'u',  U'ú', U'ù', U'ủ', U'ũ', U'ụ'}, // 9: u
    {U'ư',  U'ứ', U'ừ', U'ử', U'ữ', U'ự'}, // 10: ư
    {U'y',  U'ý', U'ỳ', U'ỷ', U'ỹ', U'ỵ'}  // 11: y
};

static const uint32_t BANG_NGUYEN_AM_HOA[12][6] = {
    {U'A',  U'Á', U'À', U'Ả', U'Ã', U'Ạ'},
    {U'Ă',  U'Ắ', U'Ằ', U'Ẳ', U'Ẵ', U'Ặ'},
    {U'Â',  U'Ấ', U'Ầ', U'Ẩ', U'Ẫ', U'Ậ'},
    {U'E',  U'É', U'È', U'Ẻ', U'Ẽ', U'Ẹ'},
    {U'Ê',  U'Ế', U'Ề', U'Ể', U'Ễ', U'Ệ'},
    {U'I',  U'Í', U'Ì', U'Ỉ', U'Ĩ', U'Ị'},
    {U'O',  U'Ó', U'Ò', U'Ỏ', U'Õ', U'Ọ'},
    {U'Ô',  U'Ố', U'Ồ', U'Ổ', U'Ỗ', U'Ộ'},
    {U'Ơ',  U'Ớ', U'Ờ', U'Ở', U'Ỡ', U'Ợ'},
    {U'U',  U'Ú', U'Ù', U'Ủ', U'Ũ', U'Ụ'},
    {U'Ư',  U'Ứ', U'Ừ', U'Ử', U'Ữ', U'Ự'},
    {U'Y',  U'Ý', U'Ỳ', U'Ỷ', U'Ỹ', U'Ỵ'}
};

bool timNguyenAm(uint32_t ma, int &nhom, int &dau, bool &hoa)
{
    for (int i = 0; i < 12; i++)
        for (int j = 0; j < 6; j++)
        {
            if (ma == BANG_NGUYEN_AM_THUONG[i][j]) { nhom = i; dau = j; hoa = false; return true; }
            if (ma == BANG_NGUYEN_AM_HOA[i][j])    { nhom = i; dau = j; hoa = true;  return true; }
        }
    return false;
}

uint32_t taoNguyenAm(int nhom, int dau, bool hoa)
{
    return hoa ? BANG_NGUYEN_AM_HOA[nhom][dau] : BANG_NGUYEN_AM_THUONG[nhom][dau];
}

bool laChuCai(uint32_t ma)
{
    if ((ma >= 'a' && ma <= 'z') || (ma >= 'A' && ma <= 'Z') || ma == U'đ' || ma == U'Đ')
        return true;
    int n, d; bool h;
    return timNguyenAm(ma, n, d, h);
}

void chenKyTuNhap(string &nhap, uint32_t c, bool batTelex)
{
    if (!batTelex || !((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')))
    {
        themUTF8(nhap, c);
        return;
    }

    vector<uint32_t> ds = giaiMaUTF8(nhap);
    size_t dauTu = ds.size();
    while (dauTu > 0 && laChuCai(ds[dauTu - 1]))
        dauTu--;

    auto ghiLai = [&]()
    {
        nhap.clear();
        for (size_t i = 0; i < ds.size(); i++)
            themUTF8(nhap, ds[i]);
    };

    if (dauTu == ds.size())
    {
        themUTF8(nhap, c);
        return;
    }

    char cl = (char)tolower((int)c);

    // 1. dd -> đ (gõ thêm d lần 3 -> hoàn tác về dd)
    if (cl == 'd')
    {
        uint32_t cuoi = ds.back();
        if (cuoi == 'd' || cuoi == 'D')
        {
            ds.back() = (cuoi == 'D') ? U'Đ' : U'đ';
            ghiLai();
            return;
        }
        if (cuoi == U'đ' || cuoi == U'Đ')
        {
            ds.back() = (cuoi == U'Đ') ? 'D' : 'd';
            ds.push_back(c);
            ghiLai();
            return;
        }
    }

    // 2. aa -> â, ee -> ê, oo -> ô (gõ lần 3 liền kề -> hoàn tác)
    if (cl == 'a' || cl == 'e' || cl == 'o')
    {
        int goc = (cl == 'a') ? 0 : (cl == 'e' ? 3 : 6);
        int dich = (cl == 'a') ? 2 : (cl == 'e' ? 4 : 7);
        int n, d; bool h;
        if (timNguyenAm(ds.back(), n, d, h))
        {
            if (n == goc)
            {
                ds.back() = taoNguyenAm(dich, d, h);
                ghiLai();
                return;
            }
            if (n == dich)
            {
                ds.back() = taoNguyenAm(goc, d, h);
                ds.push_back(c);
                ghiLai();
                return;
            }
        }
    }

    // 3. w -> ă, ơ, ư (hỗ trợ cả uo + w -> ươ, Sown / Sonw -> Sơn; gõ ww -> hoàn tác)
    if (cl == 'w')
    {
        int n, d; bool h;
        if (timNguyenAm(ds.back(), n, d, h) && (n == 1 || n == 8 || n == 10))
        {
            int goc = (n == 1) ? 0 : (n == 8 ? 6 : 9);
            ds.back() = taoNguyenAm(goc, d, h);
            if (n == 8 && ds.size() >= dauTu + 2)
            {
                int n2, d2; bool h2;
                if (timNguyenAm(ds[ds.size() - 2], n2, d2, h2) && n2 == 10)
                    ds[ds.size() - 2] = taoNguyenAm(9, d2, h2);
            }
            ds.push_back(c);
            ghiLai();
            return;
        }
        // Tìm nguyên âm cuối trong từ hiện tại để đặt dấu móc/trăng
        for (int i = (int)ds.size() - 1; i >= (int)dauTu; i--)
        {
            if (!timNguyenAm(ds[i], n, d, h))
                continue;
            if (n == 6 && i > (int)dauTu) // uo / ưo -> ươ
            {
                int nTruoc, dTruoc; bool hTruoc;
                if (timNguyenAm(ds[i - 1], nTruoc, dTruoc, hTruoc) && (nTruoc == 9 || nTruoc == 10))
                {
                    ds[i - 1] = taoNguyenAm(10, 0, hTruoc);
                    ds[i] = taoNguyenAm(8, d + dTruoc <= 5 && d == 0 ? dTruoc : d, h);
                    ghiLai();
                    return;
                }
            }
            if (n == 0 || n == 6 || n == 9)
            {
                int dich = (n == 0) ? 1 : (n == 6 ? 8 : 10);
                ds[i] = taoNguyenAm(dich, d, h);
                ghiLai();
                return;
            }
            break;
        }
    }

    // 4. Dấu thanh: s (sắc=1), f (huyền=2), r (hỏi=3), x (ngã=4), j (nặng=5), z (xóa dấu=0)
    int dauMoi = -1;
    if (cl == 's') dauMoi = 1;
    else if (cl == 'f') dauMoi = 2;
    else if (cl == 'r') dauMoi = 3;
    else if (cl == 'x') dauMoi = 4;
    else if (cl == 'j') dauMoi = 5;
    else if (cl == 'z') dauMoi = 0;

    if (dauMoi >= 0)
    {
        vector<size_t> viTriNA;
        for (size_t i = dauTu; i < ds.size(); i++)
        {
            int n, d; bool h;
            if (!timNguyenAm(ds[i], n, d, h))
                continue;
            // Bỏ 'u' trong "qu" + nguyên âm và 'i' trong "gi" + nguyên âm
            if (n == 9 && i > dauTu && (ds[i - 1] == 'q' || ds[i - 1] == 'Q') && i + 1 < ds.size())
            {
                int n2, d2; bool h2;
                if (timNguyenAm(ds[i + 1], n2, d2, h2)) continue;
            }
            if (n == 5 && i > dauTu && (ds[i - 1] == 'g' || ds[i - 1] == 'G') && i + 1 < ds.size())
            {
                int n2, d2; bool h2;
                if (timNguyenAm(ds[i + 1], n2, d2, h2)) continue;
            }
            viTriNA.push_back(i);
        }

        if (!viTriNA.empty())
        {
            int dauHienTai = 0;
            for (size_t idx : viTriNA)
            {
                int n, d; bool h;
                timNguyenAm(ds[idx], n, d, h);
                if (d != 0) dauHienTai = d;
            }

            if (dauMoi == 0 && dauHienTai == 0)
            {
                themUTF8(nhap, c);
                return;
            }

            // Gõ lặp cùng phím dấu (ví dụ "as" + "s" -> "ass") để hoàn tác khi gõ tiếng Anh
            if (dauMoi > 0 && dauHienTai == dauMoi)
            {
                for (size_t idx : viTriNA)
                {
                    int n, d; bool h;
                    timNguyenAm(ds[idx], n, d, h);
                    ds[idx] = taoNguyenAm(n, 0, h);
                }
                ds.push_back(c);
                ghiLai();
                return;
            }

            for (size_t idx : viTriNA)
            {
                int n, d; bool h;
                timNguyenAm(ds[idx], n, d, h);
                ds[idx] = taoNguyenAm(n, 0, h);
            }

            if (dauMoi > 0)
            {
                size_t chon = viTriNA[0];
                int coMu = -1;
                for (size_t k = 0; k < viTriNA.size(); k++)
                {
                    int n, d; bool h;
                    timNguyenAm(ds[viTriNA[k]], n, d, h);
                    if (n == 1 || n == 2 || n == 4 || n == 7 || n == 8 || n == 10)
                        coMu = (int)k; // nếu là "ươ" thì ưu tiên "ơ" đứng sau
                }
                if (coMu >= 0)
                    chon = viTriNA[(size_t)coMu];
                else if (viTriNA.size() == 2)
                {
                    bool coPhuAmCuoi = (viTriNA.back() + 1 < ds.size());
                    chon = coPhuAmCuoi ? viTriNA[1] : viTriNA[0];
                }
                else if (viTriNA.size() >= 3)
                    chon = viTriNA[1];

                int n, d; bool h;
                timNguyenAm(ds[chon], n, d, h);
                ds[chon] = taoNguyenAm(n, dauMoi, h);
            }
            ghiLai();
            return;
        }
    }

    themUTF8(nhap, c);
}

bool macDinhBatTelex(const string &loiNhac)
{
    if (coChua(loiNhac, "đăng nhập") || coChua(loiNhac, "Đăng nhập") ||
        coChua(loiNhac, "Mật khẩu") || coChua(loiNhac, "mật khẩu") || coChua(loiNhac, "Mat khau") ||
        coChua(loiNhac, "điện thoại") || coChua(loiNhac, "SĐT") ||
        coChua(loiNhac, "Mã ") || coChua(loiNhac, "mã ") ||
        coChua(loiNhac, "Số lượng") || coChua(loiNhac, "số lượng") ||
        coChua(loiNhac, "Giá") || coChua(loiNhac, "giá") ||
        coChua(loiNhac, "Ngày") || coChua(loiNhac, "ngày") ||
        coChua(loiNhac, "Lương") || coChua(loiNhac, "lương") ||
        coChua(loiNhac, "Tồn") || coChua(loiNhac, "tồn") ||
        coChua(loiNhac, "tiền") || coChua(loiNhac, "Tiền"))
        return false;
    return true;
}

// Font thường không có emoji -> đổi emoji sang ký tự gần giống (hoặc bỏ đi)
uint32_t kyTuThayThe(uint32_t ma)
{
    switch (ma)
    {
    case 0x2705: return 0x2713; // ✅ -> ✓
    case 0x2714: return 0x2713;
    case 0x274C: return 0x2717; // ❌ -> ✗
    case 0x26A0: return '!';    // ⚠
    case 0x2794: case 0x27A1: case 0x27A4: return 0x2192; // ➔ -> →
    case 0x2B05: return 0x2190; // ⬅ -> ←
    case 0x25BA: return 0x25B6;
    default: return 0x2022;     // còn lại -> •
    }
}

// ============================================================
// 3. BỘ ĐỆM "MÀN HÌNH": cout ghi vào đây thay vì ra terminal
// ============================================================
class BoDemManHinh : public std::streambuf
{
public:
    string noiDung;
    unsigned long phienBan = 0; // tăng mỗi lần nội dung đổi -> biết lúc nào cần dựng lại

protected:
    int overflow(int c) override
    {
        if (c != EOF)
        {
            noiDung += (char)c;
            phienBan++;
        }
        return c;
    }
    std::streamsize xsputn(const char *s, std::streamsize n) override
    {
        noiDung.append(s, (size_t)n);
        phienBan++;
        if (noiDung.size() > 300000) // giữ bộ nhớ gọn
            noiDung.erase(0, noiDung.size() - 200000);
        return n;
    }
};

// ============================================================
// 4. HIỆU ỨNG: bong bóng nền, hạt bắn khi click, vòng sóng lan
// ============================================================
struct BongBong { float x, y, r, vy, pha, alpha; sf::Color mau; };
struct HatNo { float x, y, vx, vy, song, tuoiTho, r; sf::Color mau; };
struct VongSong { float x, y, t; sf::Color mau; };

struct DongHienThi { sf::String chu; sf::Color mau; };

enum LoaiNut { NUT_THUONG, NUT_NGUY_HIEM, NUT_DONG_Y, NUT_CHUYEN_TRANG };

struct Nut
{
    float x = 0, y = 0, w = 0, h = 0;
    string nhanGoc;
    sf::String nhan; // chữ hiển thị (đã bỏ số thứ tự + emoji)
    sf::String so;   // số thứ tự hiện trong huy hiệu tròn ("" nếu không có)
    LoaiNut loai = NUT_THUONG;
    float hover = 0; // 0..1 hoạt ảnh di chuột
    float nhan_ = 0; // 0..1 hoạt ảnh nhấn
    float loe = 0;   // 1 -> 0 lóe sáng khi được chọn
    bool chua(float px, float py) const { return px >= x && px <= x + w && py >= y && py <= y + h; }
};

// ============================================================
// 5. TRẠNG THÁI TOÀN CỤC CỦA GIAO DIỆN
// ============================================================
struct TrangThai
{
    sf::RenderWindow *cuaSo = nullptr;
    sf::Font fontChu; // font đơn cách cho nội dung (bảng biểu thẳng cột)
    sf::Font fontNut; // font cho nút và tiêu đề
    bool coFontNut = false;

    BoDemManHinh boDem;
    std::streambuf *coutCu = nullptr;

    sf::Clock dongHo;      // thời gian từ lúc mở chương trình
    sf::Clock dongHoKhung; // dt giữa 2 khung hình
    float t = 0, dt = 0;
    float tMo = 0;         // thời gian từ lúc mở màn hình hiện tại (hiệu ứng hiện dần)
    float chuotX = -1000, chuotY = -1000;

    vector<BongBong> bongBong;
    vector<HatNo> hat;
    vector<VongSong> vong;

    // nội dung đã tách dòng để vẽ
    vector<DongHienThi> dong;
    unsigned long phienBanDaDung = (unsigned long)-1;
    float cuon = 0, cuonDich = 0; // dòng đầu tiên đang hiển thị (cuộn mượt)
    float caoDong = 20;
    float rongKyTu = 9;

    string tieuDeMan; // tiêu đề màn hình hiện tại
    float lac = 0;    // hiệu ứng rung khi nhập sai

#if SFML_3
    std::optional<sf::Cursor> troTay, troMuiTen, troChu;
#else
    sf::Cursor troTay, troMuiTen, troChu;
#endif
    int loaiTroHienTai = -1;
};

TrangThai *g = nullptr;

void datConTro(int loai) // 0 mũi tên, 1 bàn tay, 2 chữ I
{
    if (!g || loai == g->loaiTroHienTai)
        return;
    g->loaiTroHienTai = loai;
#if SFML_3
    std::optional<sf::Cursor> &c = loai == 1 ? g->troTay : (loai == 2 ? g->troChu : g->troMuiTen);
    if (c) g->cuaSo->setMouseCursor(*c);
#else
    g->cuaSo->setMouseCursor(loai == 1 ? g->troTay : (loai == 2 ? g->troChu : g->troMuiTen));
#endif
}

sf::String chuHienThi(const string &utf8, const sf::Font &font, bool boEmoji)
{
    sf::String kq;
    vector<uint32_t> ma = giaiMaUTF8(utf8);
    for (size_t i = 0; i < ma.size(); i++)
    {
        uint32_t c = ma[i];
        if (c == 27) // bỏ mã điều khiển ANSI kiểu ESC [ ... chữ
        {
            i++;
            if (i < ma.size() && ma[i] == '[')
                while (i + 1 < ma.size() && !((ma[i + 1] >= 'A' && ma[i + 1] <= 'Z') || (ma[i + 1] >= 'a' && ma[i + 1] <= 'z')))
                    i++;
            i++;
            continue;
        }
        if (c == 0xFE0F || c == 0xFE0E || c == 0x200D || c == '\r')
            continue;
        if (c == '\t') { kq += "    "; continue; }
        if (c < 32) continue;
        if (c < 0x80 || font.hasGlyph(c)) { kq += sf::String((KyTu32)c); continue; }
        if (boEmoji) continue;
        uint32_t thay = kyTuThayThe(c);
        if (thay < 0x80 || font.hasGlyph(thay)) kq += sf::String((KyTu32)thay);
        else kq += '*';
    }
    if (boEmoji) // bỏ khoảng trắng thừa sinh ra khi xóa emoji
    {
        sf::String gon;
        bool truocLaCach = true;
        for (size_t i = 0; i < kq.getSize(); i++)
        {
            bool laCach = kq[i] == ' ';
            if (laCach && truocLaCach) continue;
            gon += kq[i];
            truocLaCach = laCach;
        }
        while (gon.getSize() > 0 && gon[gon.getSize() - 1] == ' ')
            gon.erase(gon.getSize() - 1);
        return gon;
    }
    return kq;
}

sf::Color mauDong(const string &d)
{
    if (coChua(d, "❌") || coChua(d, "Lỗi") || coChua(d, "LỖI")) return sf::Color(255, 120, 120);
    if (coChua(d, "⚠")) return sf::Color(255, 190, 90);
    if (coChua(d, "✅") || coChua(d, "thành công") || coChua(d, "Thành công")) return sf::Color(120, 235, 160);
    if (coChua(d, "🔔")) return sf::Color(255, 225, 110);
    if (coChua(d, "═") || coChua(d, "║") || coChua(d, "─") || coChua(d, "━")) return sf::Color(110, 200, 255);
    return sf::Color(228, 232, 245);
}

void dungLaiDong()
{
    if (g->phienBanDaDung == g->boDem.phienBan)
        return;
    g->phienBanDaDung = g->boDem.phienBan;
    g->dong.clear();
    const string &s = g->boDem.noiDung;
    size_t dau = 0;
    while (dau <= s.size())
    {
        size_t cuoi = s.find('\n', dau);
        if (cuoi == string::npos) cuoi = s.size();
        string mot = s.substr(dau, cuoi - dau);
        DongHienThi d;
        d.chu = chuHienThi(mot, g->fontChu, false);
        d.mau = mauDong(mot);
        g->dong.push_back(d);
        dau = cuoi + 1;
    }
    // bỏ dòng trống ở đầu và cuối cho gọn
    while (!g->dong.empty() && g->dong.back().chu.isEmpty()) g->dong.pop_back();
    while (!g->dong.empty() && g->dong.front().chu.isEmpty()) g->dong.erase(g->dong.begin());
    g->cuonDich = 1e9f; // nội dung mới -> cuộn xuống cuối (giống terminal)
}

// Lấy tiêu đề từ nội dung (dòng chữ đầu tiên không phải đường kẻ)
string doanTieuDe()
{
    const string &s = g->boDem.noiDung;
    size_t dau = 0;
    while (dau < s.size())
    {
        size_t cuoi = s.find('\n', dau);
        if (cuoi == string::npos) cuoi = s.size();
        string d = s.substr(dau, cuoi - dau);
        string gon;
        vector<uint32_t> ma = giaiMaUTF8(d);
        for (size_t i = 0; i < ma.size(); i++)
            if (!(ma[i] >= 0x2500 && ma[i] <= 0x257F))
                themUTF8(gon, ma[i]);
        gon = catKhoangTrang(gon);
        if (!gon.empty())
            return gon;
        dau = cuoi + 1;
    }
    return "";
}

// ============================================================
// 6. VẼ HÌNH CƠ BẢN
// ============================================================
void veHopBo(float x, float y, float w, float h, float r, sf::Color nen,
             sf::Color vien = sf::Color::Transparent, float doDayVien = 0)
{
    r = min(r, min(w, h) / 2);
    const int soDiemMoiGoc = 8;
    sf::ConvexShape hinh;
    hinh.setPointCount(soDiemMoiGoc * 4);
    float tamX[4] = {x + w - r, x + r, x + r, x + w - r};
    float tamY[4] = {y + r, y + r, y + h - r, y + h - r};
    int k = 0;
    for (int goc = 0; goc < 4; goc++)
        for (int i = 0; i < soDiemMoiGoc; i++)
        {
            float a = (goc * 90 + 90.0f * i / (soDiemMoiGoc - 1)) * PI / 180;
            hinh.setPoint(k++, V(tamX[goc] + r * cos(a), tamY[goc] - r * sin(a)));
        }
    hinh.setFillColor(nen);
    if (doDayVien > 0)
    {
        hinh.setOutlineThickness(doDayVien);
        hinh.setOutlineColor(vien);
    }
    g->cuaSo->draw(hinh);
}

void veTron(float x, float y, float r, sf::Color mau, sf::Color vien = sf::Color::Transparent, float doDay = 0)
{
    sf::CircleShape c(r, 40);
    c.setOrigin(V(r, r));
    c.setPosition(V(x, y));
    c.setFillColor(mau);
    if (doDay > 0) { c.setOutlineThickness(doDay); c.setOutlineColor(vien); }
    g->cuaSo->draw(c);
}

void veGradient(float x, float y, float w, float h, sf::Color tl, sf::Color tr, sf::Color bl, sf::Color br)
{
    sf::Vertex v[4] = {
        sf::Vertex{V(x, y), tl}, sf::Vertex{V(x + w, y), tr},
        sf::Vertex{V(x, y + h), bl}, sf::Vertex{V(x + w, y + h), br}};
    g->cuaSo->draw(v, 4, sf::PrimitiveType::TriangleStrip);
}

float veChu(const sf::Font &font, const sf::String &s, unsigned co, float x, float y, sf::Color mau,
            bool dam = false)
{
    sf::Text t = taoChu(font, s, co);
    t.setFillColor(mau);
    if (dam) t.setStyle(sf::Text::Bold);
    t.setPosition(V(std::round(x), std::round(y)));
    g->cuaSo->draw(t);
    return rongChu(t);
}

float doRong(const sf::Font &font, const sf::String &s, unsigned co, bool dam = false)
{
    sf::Text t = taoChu(font, s, co);
    if (dam) t.setStyle(sf::Text::Bold);
    return rongChu(t);
}

sf::String catChoVua(const sf::Font &font, sf::String s, unsigned co, float rongToiDa)
{
    if (doRong(font, s, co) <= rongToiDa)
        return s;
    while (s.getSize() > 1 && doRong(font, s + sf::String(L"…"), co) > rongToiDa)
        s.erase(s.getSize() - 1);
    return s + sf::String(L"…");
}

// ============================================================
// 7. KHỞI TẠO
// ============================================================
void taoBongBong(BongBong &b, bool ngauNhienY)
{
    static const sf::Color bangMau[] = {sf::Color(90, 200, 255), sf::Color(190, 110, 255),
                                        sf::Color(255, 120, 200), sf::Color(110, 255, 210)};
    b.x = ngauNhien(0, (float)RONG);
    b.y = ngauNhienY ? ngauNhien(0, (float)CAO) : (float)CAO + ngauNhien(10, 80);
    b.r = ngauNhien(2, 9);
    b.vy = ngauNhien(12, 40);
    b.pha = ngauNhien(0, 2 * PI);
    b.alpha = ngauNhien(25, 80);
    b.mau = bangMau[rand() % 4];
}

void khoiTao()
{
    if (g)
        return;
    g = new TrangThai();
    srand((unsigned)time(nullptr));

    // Font đơn cách hỗ trợ tiếng Việt (ưu tiên file trong thư mục assets/ nếu có).
    // Font phải có đủ chữ có dấu như "ở", "ế" (U+1EDF, U+1EBF) mới được chọn.
    const char *dsFontChu[] = {
        "assets/font_noidung.ttf",
        "/System/Library/Fonts/SFNSMono.ttf",            // macOS
        "/System/Library/Fonts/Supplemental/Courier New.ttf",
        "C:/Windows/Fonts/consola.ttf",                  // Windows
        "C:/Windows/Fonts/cour.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf", // Linux
        "/usr/share/fonts/TTF/DejaVuSansMono.ttf",
        "/System/Library/Fonts/Menlo.ttc"};              // dự phòng (thiếu vài chữ có dấu)
    bool coFont = false;
    for (const char *p : dsFontChu)
        if (moFont(g->fontChu, p))
        {
            coFont = true;
            if (g->fontChu.hasGlyph(0x1EDF) && g->fontChu.hasGlyph(0x1EBF))
                break;
        }
    if (!coFont)
        throw LoiHeThong("Không tìm thấy font chữ. Hãy chép 1 file .ttf vào assets/font_noidung.ttf");

    const char *dsFontNut[] = {
        "assets/font_nut.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf",  // macOS
        "/Library/Fonts/Arial Unicode.ttf",
        "C:/Windows/Fonts/segoeui.ttf",                  // Windows
        "C:/Windows/Fonts/arial.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", // Linux
        "/usr/share/fonts/TTF/DejaVuSans.ttf"};
    for (const char *p : dsFontNut)
        if (moFont(g->fontNut, p)) { g->coFontNut = true; break; }
    if (!g->coFontNut)
        g->fontNut = g->fontChu;

    g->caoDong = (float)std::ceil(g->fontChu.getLineSpacing(CO_CHU_NOI_DUNG)) + 2;
    g->rongKyTu = g->fontChu.getGlyph('M', CO_CHU_NOI_DUNG, false).advance;

    string tieuDe = "Hệ thống quản lý nhà hàng";
    sf::String tieuDeCuaSo = sf::String::fromUtf8(tieuDe.begin(), tieuDe.end());
    sf::ContextSettings caiDat;
#if SFML_3
    caiDat.antiAliasingLevel = 8;
    g->cuaSo = new sf::RenderWindow(sf::VideoMode({RONG, CAO}), tieuDeCuaSo,
                                    sf::Style::Titlebar | sf::Style::Close, sf::State::Windowed, caiDat);
    g->troTay = sf::Cursor::createFromSystem(sf::Cursor::Type::Hand);
    g->troMuiTen = sf::Cursor::createFromSystem(sf::Cursor::Type::Arrow);
    g->troChu = sf::Cursor::createFromSystem(sf::Cursor::Type::Text);
#else
    caiDat.antialiasingLevel = 8;
    g->cuaSo = new sf::RenderWindow(sf::VideoMode(RONG, CAO), tieuDeCuaSo,
                                    sf::Style::Titlebar | sf::Style::Close, caiDat);
    g->troTay.loadFromSystem(sf::Cursor::Hand);
    g->troMuiTen.loadFromSystem(sf::Cursor::Arrow);
    g->troChu.loadFromSystem(sf::Cursor::Text);
#endif
    g->cuaSo->setFramerateLimit(60);
    g->cuaSo->setKeyRepeatEnabled(true);

#ifdef __APPLE__
    // Trên macOS Sonoma+, NSTextView ẩn không gắn vào cửa sổ của SFML bị lỗi với bộ gõ
    // tiếng Việt/Nhật của hệ thống (nuốt toàn bộ phím chữ cái Latinh a-z).
    // Tắt NSTextView ẩn đó để nhận trực tiếp phím vật lý + bộ gõ Telex tích hợp.
#if SFML_3
    void *nsw = (void *)g->cuaSo->getNativeHandle();
#else
    void *nsw = (void *)g->cuaSo->getSystemHandle();
#endif
    if (nsw)
    {
        id contentView = ((id(*)(id, SEL))objc_msgSend)((id)nsw, sel_registerName("contentView"));
        if (contentView)
        {
            if (Ivar iv = class_getInstanceVariable(object_getClass(contentView), "m_hiddenTextView"))
            {
                id tv = object_getIvar(contentView, iv);
                object_setIvar(contentView, iv, nullptr);
                if (tv)
                    ((void (*)(id, SEL))objc_msgSend)(tv, sel_registerName("release"));
            }
        }
    }
#endif

    g->bongBong.resize(55);
    for (size_t i = 0; i < g->bongBong.size(); i++)
        taoBongBong(g->bongBong[i], true);

    // Từ giờ mọi "cout << ..." đều đi vào khung nội dung trên cửa sổ
    g->coutCu = cout.rdbuf(&g->boDem);
}

// ============================================================
// 8. CÁC THÀNH PHẦN DÙNG CHUNG CỦA MỖI KHUNG HÌNH
// ============================================================
void batDauManHinh(const string &tieuDe)
{
    g->tieuDeMan = tieuDe;
    g->tMo = 0;
    g->dongHoKhung.restart();
}

void capNhatThoiGian()
{
    g->dt = min(g->dongHoKhung.restart().asSeconds(), 0.05f);
    g->t = g->dongHo.getElapsedTime().asSeconds();
    g->tMo += g->dt;
    g->lac = max(0.0f, g->lac - g->dt);
}

void banHat(float x, float y, sf::Color mau, int soLuong, float tocDo)
{
    for (int i = 0; i < soLuong; i++)
    {
        HatNo h;
        float goc = ngauNhien(0, 2 * PI);
        float v = ngauNhien(tocDo * 0.35f, tocDo);
        h.x = x; h.y = y;
        h.vx = cos(goc) * v; h.vy = sin(goc) * v;
        h.tuoiTho = h.song = ngauNhien(0.35f, 0.75f);
        h.r = ngauNhien(2, 4.5f);
        h.mau = tronMau(mau, sf::Color::White, ngauNhien(0, 0.6f));
        g->hat.push_back(h);
    }
    VongSong vs = {x, y, 0, mau};
    g->vong.push_back(vs);
}

void xuLySuKienChung(const SuKien &sk)
{
    if (sk.loai == SK_DONG)
        throw LoiNhap("Người dùng đã đóng cửa sổ");
    if (sk.loai == SK_CHUOT_DI || sk.loai == SK_CHUOT_XUONG || sk.loai == SK_CHUOT_LEN)
    {
        g->chuotX = sk.x;
        g->chuotY = sk.y;
    }
}

void veNen()
{
    float t = g->t;
    // Gradient 4 góc, màu thay đổi chậm theo thời gian
    sf::Color tl(18 + (int)(10 * sin(t * 0.30f)), 16, 42 + (int)(12 * sin(t * 0.20f)));
    sf::Color tr(36, 18 + (int)(8 * sin(t * 0.25f + 1)), 64);
    sf::Color bl(12, 30 + (int)(10 * sin(t * 0.35f + 2)), 58);
    sf::Color br(48 + (int)(14 * sin(t * 0.28f + 3)), 16, 58);
    veGradient(0, 0, (float)RONG, (float)CAO, tl, tr, bl, br);

    // Bong bóng bay lên, lắc lư nhẹ
    for (size_t i = 0; i < g->bongBong.size(); i++)
    {
        BongBong &b = g->bongBong[i];
        b.y -= b.vy * g->dt;
        float x = b.x + sin(t * 0.8f + b.pha) * 14;
        if (b.y < -20)
            taoBongBong(b, false);
        float nhapNhay = 0.7f + 0.3f * sin(t * 2 + b.pha);
        veTron(x, b.y, b.r * 2.2f, doTrong(b.mau, b.alpha * 0.25f * nhapNhay / 255));
        veTron(x, b.y, b.r, doTrong(b.mau, b.alpha * nhapNhay / 255));
    }

    // Quầng sáng đi theo chuột
    for (int i = 0; i < 6; i++)
        veTron(g->chuotX, g->chuotY, 160.0f - i * 24, sf::Color(140, 120, 255, 7));
}

void veThanhTren()
{
    veGradient(0, 0, (float)RONG, CAO_THANH_TREN, sf::Color(24, 22, 52, 235), sf::Color(40, 24, 70, 235),
               sf::Color(20, 20, 46, 235), sf::Color(34, 22, 62, 235));
    // đường sáng lấp lánh chạy ngang dưới thanh
    float p = fmod(g->t * 0.25f, 1.0f);
    sf::Color c1(70, 200, 255), c2(220, 90, 255);
    sf::Color a = tronMau(c1, c2, 0.5f + 0.5f * sin(p * 2 * PI));
    sf::Color b = tronMau(c2, c1, 0.5f + 0.5f * sin(p * 2 * PI));
    veGradient(0, CAO_THANH_TREN - 3, (float)RONG, 3, a, b, a, b);

    // logo: đĩa tròn nhịp đập
    float nhip = 1 + 0.06f * sin(g->t * 3);
    veTron(34, CAO_THANH_TREN / 2, 15 * nhip, sf::Color(255, 170, 70), sf::Color(255, 230, 160), 2);
    veTron(34, CAO_THANH_TREN / 2, 6 * nhip, sf::Color(255, 240, 200));
    string ten = "QUẢN LÝ NHÀ HÀNG";
    veChu(g->fontNut, sf::String::fromUtf8(ten.begin(), ten.end()), 20, 60, 15, sf::Color::White, true);

    string gio = ngayGioHienTai();
    sf::String sg = sf::String::fromUtf8(gio.begin(), gio.end());
    float w = doRong(g->fontNut, sg, 16);
    veChu(g->fontNut, sg, 16, RONG - w - 24, 18, sf::Color(190, 200, 230));

    // Tiêu đề màn hình + gạch chân chạy ra
    if (!g->tieuDeMan.empty())
    {
        float a2 = easeOut(g->tMo / 0.35f);
        sf::String s = catChoVua(g->fontNut, chuHienThi(g->tieuDeMan, g->fontNut, true), 22, RONG - 60.0f);
        float rong = veChu(g->fontNut, s, 22, 30 + (1 - a2) * -20, 70, doTrong(sf::Color(255, 255, 255), a2), true);
        veGradient(30, 104, rong * easeOut(g->tMo / 0.6f), 3, sf::Color(70, 200, 255), sf::Color(220, 90, 255),
                   sf::Color(70, 200, 255), sf::Color(220, 90, 255));
    }
}

// Khung nội dung (chữ do cout in ra), có cuộn mượt + thanh cuộn
void veNoiDung(float x, float y, float w, float h, sf::Color mauVien)
{
    dungLaiDong();
    float a = easeOut(g->tMo / 0.3f);
    y += (1 - a) * 18;                     // trượt lên khi mới mở
    x += sin(g->lac * 60) * g->lac * 18;   // rung ngang khi có lỗi

    veHopBo(x + 3, y + 6, w, h, 16, sf::Color(0, 0, 0, (uint8_t)(70 * a)));
    veHopBo(x, y, w, h, 16, sf::Color(14, 14, 34, (uint8_t)(200 * a)), doTrong(mauVien, a), 1.5f);

    float dem = 16;
    int soDongVua = max(1, (int)((h - 2 * dem) / g->caoDong));
    float cuonToiDa = (float)max(0, (int)g->dong.size() - soDongVua);
    g->cuonDich = kep(g->cuonDich, 0, cuonToiDa);
    g->cuon += (g->cuonDich - g->cuon) * min(1.0f, g->dt * 14);
    if (fabs(g->cuon - g->cuonDich) < 0.01f) g->cuon = g->cuonDich;

    int dau = (int)std::floor(g->cuon);
    float phanLe = g->cuon - dau;
    int soKyTuToiDa = (int)((w - 2 * dem - 10) / g->rongKyTu);
    for (int i = 0; i <= soDongVua; i++)
    {
        int k = dau + i;
        if (k < 0 || k >= (int)g->dong.size()) continue;
        float yy = y + dem + (i - phanLe) * g->caoDong;
        if (yy < y + dem - 2 || yy + g->caoDong > y + h - dem + 4) continue;
        sf::String s = g->dong[k].chu;
        if ((int)s.getSize() > soKyTuToiDa && soKyTuToiDa > 1)
            s = s.substring(0, soKyTuToiDa - 1) + sf::String(L"…");
        veChu(g->fontChu, s, CO_CHU_NOI_DUNG, x + dem, yy, doTrong(g->dong[k].mau, a));
    }

    if (cuonToiDa > 0) // thanh cuộn
    {
        float rayH = h - 24;
        float conH = max(30.0f, rayH * soDongVua / (float)g->dong.size());
        float conY = y + 12 + (rayH - conH) * (g->cuon / cuonToiDa);
        veHopBo(x + w - 10, y + 12, 4, rayH, 2, sf::Color(255, 255, 255, 25));
        veHopBo(x + w - 11, conY, 6, conH, 3, sf::Color(140, 170, 255, 170));
    }
}

void cuonNoiDung(float soDong) { g->cuonDich -= soDong; }

void veHieuUng()
{
    for (size_t i = 0; i < g->vong.size();)
    {
        VongSong &v = g->vong[i];
        v.t += g->dt;
        float p = v.t / 0.5f;
        if (p >= 1) { g->vong.erase(g->vong.begin() + i); continue; }
        float r = 8 + 90 * easeOut(p);
        veTron(v.x, v.y, r, sf::Color::Transparent, doTrong(v.mau, 1 - p), 3 * (1 - p) + 1);
        i++;
    }
    for (size_t i = 0; i < g->hat.size();)
    {
        HatNo &h = g->hat[i];
        h.song -= g->dt;
        if (h.song <= 0) { g->hat.erase(g->hat.begin() + i); continue; }
        h.vx *= (1 - 2.5f * g->dt);
        h.vy = h.vy * (1 - 2.5f * g->dt) + 260 * g->dt; // trọng lực nhẹ
        h.x += h.vx * g->dt;
        h.y += h.vy * g->dt;
        float p = h.song / h.tuoiTho;
        veTron(h.x, h.y, h.r * p, doTrong(h.mau, p));
        i++;
    }
}

// ============================================================
// 9. NÚT BẤM
// ============================================================
void chuanBiNut(Nut &n, const string &nhanGoc)
{
    n.nhanGoc = nhanGoc;
    string phanChu = nhanGoc;
    size_t cham = nhanGoc.find('.');
    if (cham != string::npos && cham > 0 && cham <= 3)
    {
        string so = nhanGoc.substr(0, cham);
        bool toanSo = true;
        for (size_t i = 0; i < so.size(); i++)
            if (!isdigit((unsigned char)so[i])) toanSo = false;
        if (toanSo)
        {
            n.so = sf::String(so);
            phanChu = nhanGoc.substr(cham + 1);
        }
    }
    n.nhan = chuHienThi(catKhoangTrang(phanChu), g->fontNut, true);

    string thuong = phanChu;
    if (coChua(thuong, "Quay lại") || coChua(thuong, "Đăng xuất") || coChua(thuong, "Thoát") ||
        coChua(thuong, "Không") || coChua(thuong, "Hủy"))
        n.loai = NUT_NGUY_HIEM;
    else if (coChua(thuong, "Trang sau") || coChua(thuong, "Trang trước"))
        n.loai = NUT_CHUYEN_TRANG;
    else if ((coChua(thuong, "Có") && phanChu.size() < 16) || coChua(thuong, "Xác nhận"))
        n.loai = NUT_DONG_Y;
}

void mauNut(LoaiNut loai, sf::Color &nen, sf::Color &sang, sf::Color &nhan)
{
    switch (loai)
    {
    case NUT_NGUY_HIEM:    nen = sf::Color(120, 38, 64);  sang = sf::Color(230, 70, 100);  nhan = sf::Color(255, 120, 140); break;
    case NUT_DONG_Y:       nen = sf::Color(28, 104, 80);  sang = sf::Color(40, 190, 130);  nhan = sf::Color(110, 255, 190); break;
    case NUT_CHUYEN_TRANG: nen = sf::Color(30, 84, 120);  sang = sf::Color(40, 160, 220);  nhan = sf::Color(110, 210, 255); break;
    default:               nen = sf::Color(54, 50, 120);  sang = sf::Color(110, 90, 240);  nhan = sf::Color(150, 130, 255); break;
    }
}

void veNut(Nut &n, bool dangChon, float hienDan, float treXuatHien)
{
    // hoạt ảnh trượt lên + hiện dần, mỗi nút xuất hiện trễ hơn nút trước một chút
    float a = easeOut((g->tMo - treXuatHien) / 0.35f);
    if (a <= 0) return;
    a *= hienDan;

    sf::Color nen, sang, nhan;
    mauNut(n.loai, nen, sang, nhan);

    float tiLe = 1 + 0.025f * n.hover - 0.045f * n.nhan_;
    float w = n.w * tiLe, h = n.h * tiLe;
    float x = n.x - (w - n.w) / 2;
    float y = n.y - (h - n.h) / 2 + (1 - a) * 24 + n.nhan_ * 2;

    // bóng đổ (nhỏ lại khi nhấn xuống)
    veHopBo(x + 2, y + 6 - 3 * n.nhan_, w, h, 14, sf::Color(0, 0, 0, (uint8_t)(90 * a)));
    // quầng sáng khi hover
    if (n.hover > 0.01f)
        veHopBo(x - 5, y - 5, w + 10, h + 10, 18, doTrong(sang, 0.22f * n.hover * a));

    sf::Color mau = tronMau(nen, sang, n.hover * 0.75f);
    mau = tronMau(mau, sf::Color::White, n.loe * 0.7f);
    sf::Color vien = dangChon ? tronMau(nhan, sf::Color::White, 0.5f + 0.5f * sin(g->t * 6))
                              : tronMau(sf::Color(255, 255, 255, 40), nhan, n.hover);
    veHopBo(x, y, w, h, 14, doTrong(mau, a), doTrong(vien, a), dangChon ? 2.5f : 1.2f);
    // vệt sáng mặt trên tạo cảm giác nổi khối
    veHopBo(x + 6, y + 3, w - 12, h * 0.42f, 10, sf::Color(255, 255, 255, (uint8_t)((18 + 22 * n.hover) * a)));
    // vệt sáng quét ngang khi hover
    if (n.hover > 0.05f)
    {
        float p = fmod(g->t * 0.9f, 1.6f) / 1.6f;
        float sx = x + (w + 80) * p - 60;
        if (sx > x + 8 && sx < x + w - 40)
            veGradient(sx, y + 4, 36, h - 8, sf::Color(255, 255, 255, 0), sf::Color(255, 255, 255, (uint8_t)(45 * n.hover * a)),
                       sf::Color(255, 255, 255, 0), sf::Color(255, 255, 255, (uint8_t)(45 * n.hover * a)));
    }

    float chuX = x + 20;
    if (!n.so.isEmpty())
    {
        float r = h * 0.29f;
        veTron(x + 16 + r, y + h / 2, r, doTrong(tronMau(nhan, sf::Color::White, n.hover * 0.4f), a));
        unsigned coSo = (unsigned)(r * 1.15f);
        float ws = doRong(g->fontNut, n.so, coSo, true);
        veChu(g->fontNut, n.so, coSo, x + 16 + r - ws / 2, y + h / 2 - coSo * 0.68f, doTrong(sf::Color(20, 20, 40), a), true);
        chuX = x + 16 + 2 * r + 14;
    }
    unsigned co = CO_CHU_NUT;
    sf::String chu = catChoVua(g->fontNut, n.nhan, co, x + w - chuX - 34);
    veChu(g->fontNut, chu, co, chuX, y + h / 2 - co * 0.68f, doTrong(sf::Color::White, a));

    // mũi tên nhỏ bên phải, trượt ra khi hover
    sf::String muiTen = g->fontNut.hasGlyph(0x203A) ? sf::String(L"\u203A") : sf::String(">");
    veChu(g->fontNut, muiTen, 26, x + w - 30 + 6 * n.hover, y + h / 2 - 18, doTrong(sf::Color(255, 255, 255, (uint8_t)(90 + 140 * n.hover)), a));
}

void capNhatNut(Nut &n, bool dangHover, bool dangNhan)
{
    float k = min(1.0f, g->dt * 14);
    n.hover += ((dangHover ? 1.0f : 0.0f) - n.hover) * k;
    n.nhan_ += ((dangNhan ? 1.0f : 0.0f) - n.nhan_) * min(1.0f, g->dt * 22);
    n.loe = max(0.0f, n.loe - g->dt * 3.5f);
}

void ketThucKhung()
{
    veHieuUng();
    g->cuaSo->display();
}

} // namespace

// ============================================================
// 10. CÁC HÀM CÔNG KHAI
// ============================================================
namespace GiaoDien
{

void khoiDong()
{
    khoiTao();
}

void ketThuc()
{
    if (!g)
        return;
    batDauManHinh("Tạm biệt!");
    sf::Clock c;
    while (c.getElapsedTime().asSeconds() < 1.1f && g->cuaSo->isOpen())
    {
        SuKien sk;
        while (laySuKien(*g->cuaSo, sk))
            if (sk.loai == SK_DONG) break;
        capNhatThoiGian();
        g->cuaSo->clear();
        veNen();
        veThanhTren();
        veNoiDung(30, Y_NOI_DUNG, RONG - 60.0f, CAO - Y_NOI_DUNG - 30, sf::Color(120, 140, 255, 90));
        float mo = kep(c.getElapsedTime().asSeconds() / 1.1f, 0, 1);
        veGradient(0, 0, (float)RONG, (float)CAO, sf::Color(0, 0, 0, (uint8_t)(255 * mo)), sf::Color(0, 0, 0, (uint8_t)(255 * mo)),
                   sf::Color(0, 0, 0, (uint8_t)(255 * mo)), sf::Color(0, 0, 0, (uint8_t)(255 * mo)));
        ketThucKhung();
    }
    cout.rdbuf(g->coutCu);
    g->cuaSo->close();
}

void xoaNoiDung()
{
    khoiTao();
    g->boDem.noiDung.clear();
    g->boDem.phienBan++;
    g->cuon = g->cuonDich = 0;
}

int chonMenu(const string &tieuDe, const vector<string> &cacLuaChon,
             int viTriBatDau, bool choPhepEsc, const string &noiDungPhu)
{
    khoiTao();
    if (cacLuaChon.empty())
        return -1;

    xoaNoiDung();
    if (!noiDungPhu.empty())
        cout << noiDungPhu;
    dungLaiDong();
    bool coNoiDung = !g->dong.empty();

    // ---- Bố cục nút ----
    int n = (int)cacLuaChon.size();
    vector<Nut> nut(n);
    for (int i = 0; i < n; i++)
        chuanBiNut(nut[i], cacLuaChon[i]);

    int soCot = n > (coNoiDung ? 5 : 8) ? 2 : 1;
    int soHang = (n + soCot - 1) / soCot;
    bool noiDungNgan = coNoiDung && (int)g->dong.size() <= 7 && soCot == 1;
    float hNut = (coNoiDung && !noiDungNgan) ? 46.0f : 54.0f;
    float khe = (coNoiDung && !noiDungNgan) ? 10.0f : 14.0f;
    float tongW = soCot == 1 ? 700.0f : RONG - 60.0f;
    float wNut = (tongW - khe * (soCot - 1)) / soCot;
    float tongH = soHang * hNut + (soHang - 1) * khe;
    float x0 = (RONG - tongW) / 2;

    float noiDungX = 30.0f, noiDungY = Y_NOI_DUNG, noiDungW = RONG - 60.0f, noiDungH = 0.0f;
    float y0 = 0.0f;
    if (!coNoiDung)
    {
        y0 = Y_NOI_DUNG + (CAO - Y_NOI_DUNG - tongH) / 2 - 10;
    }
    else if (noiDungNgan)
    {
        noiDungW = tongW;
        noiDungX = x0;
        noiDungH = max(110.0f, (float)g->dong.size() * g->caoDong + 38.0f);
        float khoiH = noiDungH + 26.0f + tongH;
        noiDungY = max(Y_NOI_DUNG, Y_NOI_DUNG + (CAO - Y_NOI_DUNG - khoiH) / 2 - 10);
        y0 = noiDungY + noiDungH + 26.0f;
    }
    else
    {
        y0 = CAO - 24 - tongH;
        noiDungH = y0 - 18 - Y_NOI_DUNG;
    }

    for (int i = 0; i < n; i++)
    {
        int cot = i / soHang, hang = i % soHang; // xếp dọc từng cột cho dễ đọc
        nut[i].x = x0 + cot * (wNut + khe);
        nut[i].y = y0 + hang * (hNut + khe);
        nut[i].w = wNut;
        nut[i].h = hNut;
    }

    int chon = max(0, min(viTriBatDau, n - 1));
    int dangNhan = -1, ketQua = -1;
    float tChon = 0;
    bool dungBanPhim = false; // vừa dùng phím -> ẩn hover chuột cho đỡ rối

    batDauManHinh(tieuDe.empty() ? doanTieuDe() : tieuDe);

    auto kichHoat = [&](int i, float px, float py)
    {
        if (ketQua >= 0) return;
        ketQua = i;
        chon = i;
        tChon = 0;
        nut[i].loe = 1;
        sf::Color nen, sang, nhan;
        mauNut(nut[i].loai, nen, sang, nhan);
        banHat(px, py, nhan, 28, 340);
    };

    while (true)
    {
        int hover = -1;
        if (!dungBanPhim && ketQua < 0)
            for (int i = 0; i < n; i++)
                if (nut[i].chua(g->chuotX, g->chuotY)) hover = i;

        SuKien sk;
        while (laySuKien(*g->cuaSo, sk))
        {
            xuLySuKienChung(sk);
            if (ketQua >= 0) continue; // đang chạy hiệu ứng chọn, bỏ qua thao tác mới

            if (sk.loai == SK_CHUOT_DI)
            {
                dungBanPhim = false;
                hover = -1;
                for (int i = 0; i < n; i++)
                    if (nut[i].chua(sk.x, sk.y)) hover = i;
                if (hover >= 0) chon = hover;
            }
            else if (sk.loai == SK_CHUOT_XUONG && sk.chuotTrai)
            {
                dungBanPhim = false;
                for (int i = 0; i < n; i++)
                    if (nut[i].chua(sk.x, sk.y)) dangNhan = i;
            }
            else if (sk.loai == SK_CHUOT_LEN && sk.chuotTrai)
            {
                if (dangNhan >= 0 && nut[dangNhan].chua(sk.x, sk.y))
                    kichHoat(dangNhan, sk.x, sk.y);
                dangNhan = -1;
            }
            else if (sk.loai == SK_CUON)
                cuonNoiDung(sk.cuon * 3);
            else if (sk.loai == SK_PHIM)
            {
                dungBanPhim = true;
                if (sk.phim == sf::Keyboard::Key::Up) chon = (chon - 1 + n) % n;
                else if (sk.phim == sf::Keyboard::Key::Down || sk.phim == sf::Keyboard::Key::Tab) chon = (chon + 1) % n;
                else if (sk.phim == sf::Keyboard::Key::Left && soCot > 1) chon = max(0, chon - soHang);
                else if (sk.phim == sf::Keyboard::Key::Right && soCot > 1) chon = min(n - 1, chon + soHang);
                else if (sk.phim == sf::Keyboard::Key::PageUp) cuonNoiDung(10);
                else if (sk.phim == sf::Keyboard::Key::PageDown) cuonNoiDung(-10);
                else if (sk.phim == sf::Keyboard::Key::Enter || sk.phim == sf::Keyboard::Key::Space)
                    kichHoat(chon, nut[chon].x + nut[chon].w / 2, nut[chon].y + nut[chon].h / 2);
                else if (sk.phim == sf::Keyboard::Key::Escape && choPhepEsc)
                    return -1;
                else
                {
                    uint32_t ch = phimSangKyTu(sk);
                    if (ch >= '0' && ch <= '9')
                    {
                        string so(1, (char)ch);
                        for (int i = 0; i < n; i++)
                            if (nut[i].so == sf::String(so))
                            {
                                kichHoat(i, nut[i].x + nut[i].w / 2, nut[i].y + nut[i].h / 2);
                                break;
                            }
                    }
                }
            }
            else if (sk.loai == SK_KY_TU && sk.kyTu >= '0' && sk.kyTu <= '9')
            {
                // bấm số: chọn mục có dạng "<số>. ..."
                string so(1, (char)sk.kyTu);
                for (int i = 0; i < n; i++)
                    if (nut[i].so == sf::String(so))
                    {
                        kichHoat(i, nut[i].x + nut[i].w / 2, nut[i].y + nut[i].h / 2);
                        break;
                    }
            }
        }

        capNhatThoiGian();
        if (ketQua >= 0)
        {
            tChon += g->dt;
            if (tChon > 0.28f)
                return ketQua;
        }
        datConTro(hover >= 0 ? 1 : 0);

        for (int i = 0; i < n; i++)
            capNhatNut(nut[i], i == hover || (ketQua < 0 && dungBanPhim && i == chon), i == dangNhan && i == hover);

        g->cuaSo->clear();
        veNen();
        veThanhTren();
        if (coNoiDung)
            veNoiDung(noiDungX, noiDungY, noiDungW, noiDungH, sf::Color(120, 140, 255, 90));
        else
        {
            // thẻ mờ phía sau các nút cho nổi bật
            float a = easeOut(g->tMo / 0.4f);
            veHopBo(x0 - 30, y0 - 30, tongW + 60, tongH + 60, 24, sf::Color(14, 14, 34, (uint8_t)(150 * a)),
                    sf::Color(140, 120, 255, (uint8_t)(70 * a)), 1.5f);
        }
        // nút chưa được chọn sẽ mờ đi khi một nút vừa được bấm
        float mo = ketQua >= 0 ? 1 - easeOut(tChon / 0.28f) * 0.6f : 1.0f;
        for (int i = 0; i < n; i++)
            veNut(nut[i], i == chon && (dungBanPhim || hover < 0), i == ketQua ? 1.0f : mo, 0.04f * i);
        ketThucKhung();
    }
}

string nhapDong(const string &loiNhac)
{
    khoiTao();
    string nhap;
    bool laMatKhau = coChua(loiNhac, "Mật khẩu") || coChua(loiNhac, "mật khẩu") || coChua(loiNhac, "Mat khau");
    bool hienMatKhau = false;
    bool batTelex = !laMatKhau && macDinhBatTelex(loiNhac);

    // Có thông báo cảnh báo vừa in ra (nhập sai) -> rung ô nhập
    dungLaiDong();
    if (!g->dong.empty())
    {
        if (g->dong.back().mau == sf::Color(255, 190, 90) || g->dong.back().mau == sf::Color(255, 120, 120))
            g->lac = 0.45f;
    }

    string tieuDe = doanTieuDe();
    batDauManHinh(tieuDe.empty() ? "Nhập thông tin" : tieuDe);
    float lacGiu = g->lac;
    g->tMo = 0.3f; // không chạy lại hiệu ứng hiện dần giữa các ô nhập liên tiếp
    g->lac = lacGiu;

    const float hThanh = 128;
    const float yThanh = CAO - hThanh - 20;
    float oX = 50, oY = yThanh + 54, oW = RONG - 100 - 200, oH = 48;
    Nut nutOk;
    chuanBiNut(nutOk, "Xác nhận");
    nutOk.loai = NUT_DONG_Y;
    nutOk.x = oX + oW + 16; nutOk.y = oY; nutOk.w = 184 - 16; nutOk.h = oH;
    sf::String nhacHien = chuHienThi(catKhoangTrang(loiNhac), g->fontNut, true);

    bool dangNhan = false, daGui = false;
    float tGui = 0, tGo = 0;

    while (true)
    {
        bool hoverOk = !daGui && nutOk.chua(g->chuotX, g->chuotY);
        bool hoverO = g->chuotX >= oX && g->chuotX <= oX + oW && g->chuotY >= oY && g->chuotY <= oY + oH;
        float xXoa = oX + oW - (laMatKhau ? 56.0f : 24.0f);
        bool hoverMat = laMatKhau && g->chuotX >= oX + oW - 40 && g->chuotX <= oX + oW && hoverO;
        bool hoverXoa = !nhap.empty() && hoverO && fabs(g->chuotX - xXoa) <= 14.0f;
        float tlW = 166.0f, tlH = 28.0f, tlX = RONG - 50.0f - tlW, tlY = yThanh + 14.0f;
        bool hoverTelex = !laMatKhau && g->chuotX >= tlX && g->chuotX <= tlX + tlW &&
                          g->chuotY >= tlY && g->chuotY <= tlY + tlH;

        auto hieuUngGo = [&](uint32_t c)
        {
            if (c < 32 || c == 127 || (c >= 0xF700 && c <= 0xF8FF))
                return;
            chenKyTuNhap(nhap, c, batTelex);
            tGo = 0;
            sf::String hien = laMatKhau && !hienMatKhau ? sf::String() : sf::String::fromUtf8(nhap.begin(), nhap.end());
            float cx = oX + 16 + (laMatKhau && !hienMatKhau ? giaiMaUTF8(nhap).size() * 13.0f : doRong(g->fontNut, hien, 20));
            for (int i = 0; i < 4; i++)
            {
                HatNo h;
                float goc = ngauNhien(-PI, 0);
                h.x = min(cx, oX + oW - 50); h.y = oY + oH / 2;
                h.vx = cos(goc) * ngauNhien(40, 120); h.vy = sin(goc) * ngauNhien(40, 120);
                h.tuoiTho = h.song = ngauNhien(0.2f, 0.4f);
                h.r = ngauNhien(1.5f, 3);
                h.mau = sf::Color(150, 220, 255);
                g->hat.push_back(h);
            }
        };

        vector<SuKien> dsSuKien;
        SuKien tam;
        while (laySuKien(*g->cuaSo, tam))
            dsSuKien.push_back(tam);

        for (size_t idx = 0; idx < dsSuKien.size(); idx++)
        {
            const SuKien &sk = dsSuKien[idx];
            xuLySuKienChung(sk);
            if (daGui) continue;
            if (sk.loai == SK_CHUOT_XUONG && sk.chuotTrai)
            {
                if (nutOk.chua(sk.x, sk.y)) dangNhan = true;
                else if (hoverMat) hienMatKhau = !hienMatKhau;
                else if (hoverXoa) { nhap.clear(); tGo = 0; banHat(sk.x, sk.y, sf::Color(255, 140, 160), 12, 180); }
                else if (!laMatKhau && sk.x >= tlX && sk.x <= tlX + tlW && sk.y >= tlY && sk.y <= tlY + tlH)
                {
                    batTelex = !batTelex;
                    banHat(sk.x, sk.y, batTelex ? sf::Color(110, 255, 190) : sf::Color(140, 170, 255), 14, 200);
                }
            }
            else if (sk.loai == SK_CHUOT_LEN && sk.chuotTrai)
            {
                if (dangNhan && nutOk.chua(sk.x, sk.y))
                {
                    daGui = true;
                    nutOk.loe = 1;
                    banHat(sk.x, sk.y, sf::Color(110, 255, 190), 26, 320);
                }
                dangNhan = false;
            }
            else if (sk.loai == SK_CUON)
                cuonNoiDung(sk.cuon * 3);
            else if (sk.loai == SK_PHIM)
            {
                if (sk.phim == sf::Keyboard::Key::Enter)
                {
                    daGui = true;
                    nutOk.loe = 1;
                    banHat(nutOk.x + nutOk.w / 2, nutOk.y + nutOk.h / 2, sf::Color(110, 255, 190), 26, 320);
                }
                else if (sk.phim == sf::Keyboard::Key::Backspace)
                {
                    if (sk.ctrl) nhap.clear();
                    else xoaKyTuCuoiUTF8(nhap);
                    tGo = 0;
                }
                else if (sk.phim == sf::Keyboard::Key::Escape)
                    nhap.clear();
                else if (sk.phim == sf::Keyboard::Key::PageUp) cuonNoiDung(10);
                else if (sk.phim == sf::Keyboard::Key::PageDown) cuonNoiDung(-10);
                else if (sk.phim == sf::Keyboard::Key::Space && sk.ctrl && !laMatKhau)
                    batTelex = !batTelex;
                else if (sk.phim == sf::Keyboard::Key::V && sk.ctrl)
                {
                    sf::String danU = sf::Clipboard::getString();
                    for (size_t i = 0; i < danU.getSize(); i++)
                        if (danU[i] >= 32 && danU[i] != 127) themUTF8(nhap, danU[i]);
                    tGo = 0;
                }
                else
                {
                    // Dự phòng trực tiếp từ mã phím vật lý (tránh lỗi IME hệ thống nuốt chữ Latinh)
                    bool coSuKienKyTuKemTheo = (idx + 1 < dsSuKien.size() && dsSuKien[idx + 1].loai == SK_KY_TU);
                    if (!coSuKienKyTuKemTheo)
                    {
                        uint32_t ch = phimSangKyTu(sk);
                        if (ch != 0)
                            hieuUngGo(ch);
                    }
                }
            }
            else if (sk.loai == SK_KY_TU)
            {
                hieuUngGo(sk.kyTu);
            }
        }

        capNhatThoiGian();
        tGo += g->dt;
        if (daGui)
        {
            tGui += g->dt;
            if (tGui > 0.16f)
            {
                // ghi lại vào nội dung giống như terminal đã hiện
                cout << loiNhac << (laMatKhau ? string(giaiMaUTF8(nhap).size(), '*') : nhap) << "\n";
                datConTro(0);
                return nhap;
            }
        }
        datConTro(hoverOk || hoverMat || hoverXoa || hoverTelex ? 1 : (hoverO ? 2 : 0));
        capNhatNut(nutOk, hoverOk, dangNhan && hoverOk);

        g->cuaSo->clear();
        veNen();
        veThanhTren();
        veNoiDung(30, Y_NOI_DUNG, RONG - 60.0f, yThanh - 16 - Y_NOI_DUNG, sf::Color(120, 140, 255, 90));

        // Thanh nhập liệu
        float rung = sin(g->lac * 70) * g->lac * 22;
        float tx = 30 + rung;
        veHopBo(tx + 3, yThanh + 6, RONG - 60.0f, hThanh, 18, sf::Color(0, 0, 0, 80));
        veHopBo(tx, yThanh, RONG - 60.0f, hThanh, 18, sf::Color(22, 20, 50, 230),
                g->lac > 0 ? sf::Color(255, 120, 120, 200) : sf::Color(120, 140, 255, 110), 1.5f);
        sf::String nhac = catChoVua(g->fontNut, nhacHien, 18, RONG - 320.0f);
        veChu(g->fontNut, nhac, 18, oX + rung, yThanh + 16, sf::Color(200, 210, 255), true);

        if (!laMatKhau) // Nút click chuột chuyển chế độ gõ VN Telex / EN (Latin)
        {
            sf::Color nenTl = batTelex ? (hoverTelex ? sf::Color(42, 165, 125) : sf::Color(28, 120, 92))
                                       : (hoverTelex ? sf::Color(85, 95, 175) : sf::Color(55, 60, 120));
            sf::Color vienTl = batTelex ? sf::Color(110, 255, 195) : sf::Color(150, 175, 255);
            veHopBo(tlX + rung, tlY, tlW, tlH, 14, nenTl, vienTl, hoverTelex ? 1.8f : 1.2f);
            string nhanTl = batTelex ? "Bộ gõ: VN Telex" : "Bộ gõ: EN (Latin)";
            sf::String sTl = sf::String::fromUtf8(nhanTl.begin(), nhanTl.end());
            float wTl = doRong(g->fontNut, sTl, 14, true);
            veChu(g->fontNut, sTl, 14, tlX + rung + (tlW - wTl) / 2, tlY + 5, sf::Color::White, true);
        }

        // Ô nhập với viền phát sáng nhịp nhàng
        float nhip = 0.5f + 0.5f * sin(g->t * 3);
        sf::Color vienO = g->lac > 0 ? sf::Color(255, 110, 110) : tronMau(sf::Color(90, 170, 255), sf::Color(200, 120, 255), nhip);
        veHopBo(oX - 4 + rung, oY - 4, oW + 8, oH + 8, 14, doTrong(vienO, 0.18f));
        veHopBo(oX + rung, oY, oW, oH, 12, sf::Color(10, 10, 26, 240), vienO, 2);

        float chuX = oX + 16 + rung;
        float demPhai = (laMatKhau ? 40.0f : 0.0f) + (!nhap.empty() ? 32.0f : 0.0f);
        float rongToiDa = oW - 32 - demPhai;
        float cuoiChu = chuX;
        if (laMatKhau && !hienMatKhau)
        {
            size_t soKyTu = giaiMaUTF8(nhap).size();
            for (size_t i = 0; i < soKyTu && 13.0f * i < rongToiDa; i++)
                veTron(chuX + 6 + 13.0f * i, oY + oH / 2, 4.5f, sf::Color(230, 235, 255));
            cuoiChu = chuX + 13.0f * min((float)soKyTu, rongToiDa / 13.0f);
        }
        else
        {
            sf::String s = chuHienThi(nhap, g->fontNut, false);
            // chữ dài quá ô -> chỉ hiện phần cuối
            while (s.getSize() > 0 && doRong(g->fontNut, s, 20) > rongToiDa)
                s.erase(0);
            cuoiChu = chuX + veChu(g->fontNut, s, 20, chuX, oY + oH / 2 - 14, sf::Color::White);
            if (nhap.empty())
            {
                string goiY = "Nhập tại đây rồi nhấn Enter hoặc bấm Xác nhận...";
                veChu(g->fontNut, sf::String::fromUtf8(goiY.begin(), goiY.end()), 17, chuX + 4, oY + oH / 2 - 11,
                      sf::Color(140, 150, 190, (uint8_t)(110 + 60 * nhip)));
            }
        }
        // con trỏ nhấp nháy (luôn sáng ngay sau khi gõ)
        if (tGo < 0.5f || fmod(g->t, 1.0f) < 0.55f)
            veHopBo(cuoiChu + 2, oY + 11, 2.5f, oH - 22, 1, sf::Color(150, 220, 255));

        if (!nhap.empty()) // nút "×" xóa nhanh bằng click chuột
        {
            float cx = xXoa + rung, cy = oY + oH / 2;
            sf::Color mx = hoverXoa ? sf::Color(255, 130, 150) : sf::Color(110, 120, 165, 180);
            veTron(cx, cy, 10, hoverXoa ? sf::Color(255, 90, 120, 55) : sf::Color(255, 255, 255, 18), mx, 1.2f);
            for (int chieu = -1; chieu <= 1; chieu += 2)
            {
                sf::RectangleShape cheo(V(10, 2));
                cheo.setOrigin(V(5, 1));
                cheo.setPosition(V(cx, cy));
                cheo.setRotation(
#if SFML_3
                    sf::degrees(45.0f * chieu)
#else
                    45.0f * chieu
#endif
                );
                cheo.setFillColor(hoverXoa ? sf::Color::White : mx);
                g->cuaSo->draw(cheo);
            }
        }

        if (laMatKhau) // nút "con mắt" hiện/ẩn mật khẩu
        {
            float ex = oX + oW - 24 + rung, ey = oY + oH / 2;
            sf::Color me = hoverMat ? sf::Color(200, 220, 255) : sf::Color(130, 140, 180);
            veTron(ex, ey, 9, sf::Color::Transparent, me, 2);
            veTron(ex, ey, 3.5f, me);
            if (!hienMatKhau)
            {
                sf::RectangleShape gach(V(26, 2.5f));
                gach.setOrigin(V(13, 1.25f));
                gach.setPosition(V(ex, ey));
                gach.setRotation(
#if SFML_3
                    sf::degrees(-40)
#else
                    -40
#endif
                );
                gach.setFillColor(me);
                g->cuaSo->draw(gach);
            }
        }

        nutOk.x = oX + oW + 16 + rung;
        veNut(nutOk, false, 1, 0);
        ketThucKhung();
    }
}

void dungManHinh(const string &thongBao)
{
    khoiTao();
    dungLaiDong();
    bool coLoi = false;
    for (int i = (int)g->dong.size() - 1; i >= 0 && i >= (int)g->dong.size() - 4; i--)
        if (g->dong[i].mau == sf::Color(255, 120, 120)) coLoi = true;

    string tieuDe = doanTieuDe();
    batDauManHinh(coLoi ? "Có lỗi xảy ra" : (tieuDe.empty() ? "Thông báo" : tieuDe));
    if (coLoi) g->lac = 0.4f;

    Nut nut;
    chuanBiNut(nut, coLoi ? "Đã hiểu" : "Tiếp tục");
    nut.loai = coLoi ? NUT_NGUY_HIEM : NUT_DONG_Y;
    nut.w = 300; nut.h = 54;
    nut.x = (RONG - nut.w) / 2;
    nut.y = CAO - nut.h - 30;

    string goiY = catKhoangTrang(thongBao);
    if (goiY.empty() || coChua(goiY, "ENTER")) goiY = "Bấm nút hoặc nhấn Enter để tiếp tục";
    sf::String goiYHien = chuHienThi(goiY, g->fontNut, true);

    bool dangNhan = false, daBam = false;
    float tBam = 0;
    while (true)
    {
        bool hover = !daBam && nut.chua(g->chuotX, g->chuotY);
        SuKien sk;
        while (laySuKien(*g->cuaSo, sk))
        {
            xuLySuKienChung(sk);
            if (daBam) continue;
            if (sk.loai == SK_CHUOT_XUONG && sk.chuotTrai && nut.chua(sk.x, sk.y)) dangNhan = true;
            else if (sk.loai == SK_CHUOT_LEN && sk.chuotTrai)
            {
                if (dangNhan && nut.chua(sk.x, sk.y))
                {
                    daBam = true; nut.loe = 1;
                    banHat(sk.x, sk.y, coLoi ? sf::Color(255, 120, 140) : sf::Color(110, 255, 190), 28, 340);
                }
                dangNhan = false;
            }
            else if (sk.loai == SK_CUON) cuonNoiDung(sk.cuon * 3);
            else if (sk.loai == SK_PHIM)
            {
                if (sk.phim == sf::Keyboard::Key::Enter || sk.phim == sf::Keyboard::Key::Space)
                {
                    daBam = true; nut.loe = 1;
                    banHat(nut.x + nut.w / 2, nut.y + nut.h / 2, coLoi ? sf::Color(255, 120, 140) : sf::Color(110, 255, 190), 28, 340);
                }
                else if (sk.phim == sf::Keyboard::Key::Up) cuonNoiDung(1);
                else if (sk.phim == sf::Keyboard::Key::Down) cuonNoiDung(-1);
                else if (sk.phim == sf::Keyboard::Key::PageUp) cuonNoiDung(10);
                else if (sk.phim == sf::Keyboard::Key::PageDown) cuonNoiDung(-10);
            }
        }
        capNhatThoiGian();
        if (daBam)
        {
            tBam += g->dt;
            if (tBam > 0.22f) { datConTro(0); return; }
        }
        datConTro(hover ? 1 : 0);
        capNhatNut(nut, hover, dangNhan && hover);

        g->cuaSo->clear();
        veNen();
        veThanhTren();
        veNoiDung(30, Y_NOI_DUNG, RONG - 60.0f, nut.y - 44 - Y_NOI_DUNG,
                  coLoi ? sf::Color(255, 110, 120, (uint8_t)(120 + 100 * sin(g->t * 5))) : sf::Color(120, 140, 255, 90));
        float wg = doRong(g->fontNut, goiYHien, 15);
        veChu(g->fontNut, goiYHien, 15, (RONG - wg) / 2, nut.y - 32, sf::Color(170, 180, 220, 200));
        veNut(nut, true, 1, 0.1f);
        ketThucKhung();
    }
}

} // namespace GiaoDien

#endif // CHE_DO_CONSOLE
