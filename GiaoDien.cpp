#ifndef CHE_DO_CONSOLE

#ifdef _WIN32
#define byte win_byte_override
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#undef byte
#endif

#include "GiaoDien.h"
#include "Utils.h"
#include "Loi.h"

#include <SFML/Graphics.hpp>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <exception>
#include <fstream>
#include <iostream>
#include <streambuf>
#include <unordered_map>

#ifdef __APPLE__
#include <ApplicationServices/ApplicationServices.h>
#include <objc/message.h>
#include <objc/runtime.h>
#endif

// Tương thích ngược cho MinGW GCC < 14 hoặc bản MSVCRT trên Windows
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

#include <optional>

using namespace std;

namespace
{
// ============================================================
// 0. HẰNG SỐ BỐ CỤC & BẢNG MÀU "OBSIDIAN BISTRO"
// ============================================================
const unsigned RONG = 1200;
const unsigned CAO = 760;
const float CAO_NAV = 62.0f;
const float Y_NOI_DUNG = 126.0f;
const unsigned CO_CHU_NOI_DUNG = 15;
const unsigned CO_CHU_NUT = 16;
const float PI = 3.14159265f;

// Bảng màu chủ đạo (nhà hàng hiện đại: nền tối sâu + nhấn vàng hổ phách ấm + kính mờ, tăng độ tương phản chữ)
const sf::Color MAU_ACCENT(245, 166, 35);      // Vàng hổ phách
const sf::Color MAU_ACCENT_2(255, 107, 107);   // San hô ấm
const sf::Color MAU_SUCCESS(52, 211, 153);     // Xanh ngọc
const sf::Color MAU_INFO(96, 165, 250);        // Xanh dương dịu
const sf::Color MAU_WARNING(251, 191, 36);     // Vàng cảnh báo
const sf::Color MAU_DANGER(248, 113, 113);     // Đỏ san hô
const sf::Color MAU_PURPLE(167, 139, 250);     // Tím lavender
const sf::Color MAU_TEXT(248, 250, 252);       // Trắng sắc nét, độ tương phản cao
const sf::Color MAU_MUTED(170, 184, 204);      // Xám sáng dễ đọc hơn trên nền tối
const sf::Color MAU_CARD(22, 27, 42, 230);     // Nền thẻ kính mờ
const sf::Color MAU_CARD_ALT(28, 35, 54, 238); // Nền thẻ phụ / hover
const sf::Color MAU_BORDER(255, 255, 255, 28); // Viền mảnh

// ============================================================
// 1. TIỆN ÍCH ĐỒ HỌA & SỰ KIỆN SFML 3
// ============================================================
typedef char32_t KyTu32;

sf::Vector2f V(float x, float y) { return sf::Vector2f(x, y); }

sf::FloatRect rectF(float x, float y, float w, float h)
{
    return sf::FloatRect({x, y}, {w, h});
}

sf::Vertex taoDinh(float x, float y, sf::Color mau)
{
    return sf::Vertex{V(x, y), mau};
}

template <typename Shape>
void datXoay(Shape &s, float doGoc)
{
    s.setRotation(sf::degrees(doGoc));
}

sf::String sfU8(const string &s)
{
    return sf::String::fromUtf8(s.begin(), s.end());
}

bool moFont(sf::Font &font, const string &duongDan)
{
    ifstream thu(duongDan.c_str());
    if (!thu.good())
        return false;
    return font.openFromFile(duongDan);
}

sf::Text taoChu(const sf::Font &font, const sf::String &noiDung, unsigned co)
{
    return sf::Text(font, noiDung, co);
}

float rongChu(const sf::Text &t)
{
    sf::FloatRect r = t.getLocalBounds();
    return r.position.x + r.size.x;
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

void dongBoViewDPI(sf::RenderWindow &cuaSo);
const sf::View &layViewGoc(const sf::RenderWindow &cuaSo);

bool laySuKien(sf::RenderWindow &cuaSo, SuKien &sk)
{
    sk = SuKien();
    auto doiToaDo = [&](int px, int py)
    {
        sf::Vector2f p = cuaSo.mapPixelToCoords(sf::Vector2i(px, py), layViewGoc(cuaSo));
        sk.x = p.x;
        sk.y = p.y;
    };
    std::optional<sf::Event> e = cuaSo.pollEvent();
    if (!e)
        return false;
    if (e->is<sf::Event::Closed>())
        sk.loai = SK_DONG;
    else if (e->is<sf::Event::Resized>())
        dongBoViewDPI(cuaSo);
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
}

// ============================================================
// 2. TIỆN ÍCH MÀU SẮC, CHUYỂN ĐỘNG, CHUỖI UTF-8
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

sf::Color doTrong(sf::Color c, float heSo)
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

bool laDuongKe(const string &s)
{
    vector<uint32_t> ma = giaiMaUTF8(catKhoangTrang(s));
    if (ma.size() < 4) return false;
    int dem = 0;
    for (uint32_t c : ma)
    {
        if ((c >= 0x2500 && c <= 0x257F) || c == '=' || c == '-' || c == '_')
            dem++;
        else if (c != ' ')
            return false;
    }
    return dem >= 4;
}

// Bỏ emoji, ký tự kẻ khung box-drawing và mã ANSI -> chuỗi UTF-8 sạch để phân tích / hiển thị
string lamSachUTF8(const string &utf8, bool boKhung = true)
{
    vector<uint32_t> ma = giaiMaUTF8(utf8);
    string kq;
    bool truocLaCach = true;
    for (size_t i = 0; i < ma.size(); i++)
    {
        uint32_t c = ma[i];
        if (c == 27)
        {
            i++;
            if (i < ma.size() && ma[i] == '[')
                while (i + 1 < ma.size() && !((ma[i + 1] >= 'A' && ma[i + 1] <= 'Z') || (ma[i + 1] >= 'a' && ma[i + 1] <= 'z')))
                    i++;
            i++;
            continue;
        }
        if (c == '\r' || c == 0xFE0F || c == 0xFE0E || c == 0x200D)
            continue;
        if (c == '\t') c = ' ';
        // Bỏ emoji & biểu tượng không có trong font thường
        if (c >= 0x1F000) continue;
        if ((c >= 0x2600 && c <= 0x27BF) || (c >= 0x2B00 && c <= 0x2BFF) || (c >= 0x2300 && c <= 0x23FF))
            continue;
        if (boKhung && c >= 0x2500 && c <= 0x257F)
            continue;
        if (c < 32) continue;
        if (c == ' ')
        {
            if (truocLaCach) continue;
            truocLaCach = true;
            kq += ' ';
        }
        else
        {
            truocLaCach = false;
            themUTF8(kq, c);
        }
    }
    return catKhoangTrang(kq);
}

vector<string> tachDong(const string &s)
{
    vector<string> kq;
    size_t dau = 0;
    while (dau <= s.size())
    {
        size_t cuoi = s.find('\n', dau);
        if (cuoi == string::npos) cuoi = s.size();
        string d = s.substr(dau, cuoi - dau);
        if (!d.empty() && d.back() == '\r') d.pop_back();
        kq.push_back(d);
        if (cuoi == s.size()) break;
        dau = cuoi + 1;
    }
    return kq;
}

bool laMaCode(const string &s)
{
    if (s.size() < 2 || s.size() > 16) return false;
    bool coChu = false;
    for (char c : s)
    {
        if (isupper((unsigned char)c)) coChu = true;
        else if (!isdigit((unsigned char)c) && c != '-') return false;
    }
    return coChu;
}

bool laChuoiTien(const string &s)
{
    return coChua(s, "VND");
}

double chuyenSoThuc(const string &s)
{
    string digits;
    for (char c : s)
        if (isdigit((unsigned char)c)) digits += c;
    if (digits.empty()) return 0;
    return atof(digits.c_str());
}

string layChuCaiDau(const string &hoTen)
{
    vector<string> tu = tachChuoi(lamSachUTF8(hoTen), ' ');
    vector<string> loc;
    for (const string &t : tu)
        if (!t.empty()) loc.push_back(t);
    if (loc.empty()) return "?";
    string kq;
    auto dauKyTu = [](const string &w) -> string {
        vector<uint32_t> m = giaiMaUTF8(w);
        if (m.empty()) return "";
        string r;
        themUTF8(r, m[0]);
        return r;
    };
    if (loc.size() == 1) return dauKyTu(loc[0]);
    return dauKyTu(loc.front()) + dauKyTu(loc.back());
}

// Bỏ tiền tố "<số>. " ở đầu mục
string boSoThuTu(const string &s, string &soOut)
{
    soOut.clear();
    string t = catKhoangTrang(s);
    size_t cham = t.find('.');
    if (cham != string::npos && cham > 0 && cham <= 3)
    {
        string so = t.substr(0, cham);
        bool toanSo = true;
        for (char c : so)
            if (!isdigit((unsigned char)c)) toanSo = false;
        if (toanSo)
        {
            soOut = so;
            return catKhoangTrang(t.substr(cham + 1));
        }
    }
    return t;
}

// ============================================================
// 2B. ÁNH XẠ PHÍM VẬT LÝ -> KÝ TỰ & BỘ GÕ TIẾNG VIỆT TELEX TÍCH HỢP
// (Giữ nguyên logic đã hoạt động ổn định trên Windows & macOS Sonoma+)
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

static const uint32_t BANG_NGUYEN_AM_THUONG[12][6] = {
    {U'a', U'á', U'à', U'ả', U'ã', U'ạ'},
    {U'ă', U'ắ', U'ằ', U'ẳ', U'ẵ', U'ặ'},
    {U'â', U'ấ', U'ầ', U'ẩ', U'ẫ', U'ậ'},
    {U'e', U'é', U'è', U'ẻ', U'ẽ', U'ẹ'},
    {U'ê', U'ế', U'ề', U'ể', U'ễ', U'ệ'},
    {U'i', U'í', U'ì', U'ỉ', U'ĩ', U'ị'},
    {U'o', U'ó', U'ò', U'ỏ', U'õ', U'ọ'},
    {U'ô', U'ố', U'ồ', U'ổ', U'ỗ', U'ộ'},
    {U'ơ', U'ớ', U'ờ', U'ở', U'ỡ', U'ợ'},
    {U'u', U'ú', U'ù', U'ủ', U'ũ', U'ụ'},
    {U'ư', U'ứ', U'ừ', U'ử', U'ữ', U'ự'},
    {U'y', U'ý', U'ỳ', U'ỷ', U'ỹ', U'ỵ'}
};

static const uint32_t BANG_NGUYEN_AM_HOA[12][6] = {
    {U'A', U'Á', U'À', U'Ả', U'Ã', U'Ạ'},
    {U'Ă', U'Ắ', U'Ằ', U'Ẳ', U'Ẵ', U'Ặ'},
    {U'Â', U'Ấ', U'Ầ', U'Ẩ', U'Ẫ', U'Ậ'},
    {U'E', U'É', U'È', U'Ẻ', U'Ẽ', U'Ẹ'},
    {U'Ê', U'Ế', U'Ề', U'Ể', U'Ễ', U'Ệ'},
    {U'I', U'Í', U'Ì', U'Ỉ', U'Ĩ', U'Ị'},
    {U'O', U'Ó', U'Ò', U'Ỏ', U'Õ', U'Ọ'},
    {U'Ô', U'Ố', U'Ồ', U'Ổ', U'Ỗ', U'Ộ'},
    {U'Ơ', U'Ớ', U'Ờ', U'Ở', U'Ỡ', U'Ợ'},
    {U'U', U'Ú', U'Ù', U'Ủ', U'Ũ', U'Ụ'},
    {U'Ư', U'Ứ', U'Ừ', U'Ử', U'Ữ', U'Ự'},
    {U'Y', U'Ý', U'Ỳ', U'Ỷ', U'Ỹ', U'Ỵ'}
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

    if (cl == 'd')
    {
        uint32_t cuoi = ds.back();
        if (cuoi == 'd' || cuoi == 'D') { ds.back() = (cuoi == 'D') ? U'Đ' : U'đ'; ghiLai(); return; }
        if (cuoi == U'đ' || cuoi == U'Đ') { ds.back() = (cuoi == U'Đ') ? 'D' : 'd'; ds.push_back(c); ghiLai(); return; }
    }

    if (cl == 'a' || cl == 'e' || cl == 'o')
    {
        int goc = (cl == 'a') ? 0 : (cl == 'e' ? 3 : 6);
        int dich = (cl == 'a') ? 2 : (cl == 'e' ? 4 : 7);
        int n, d; bool h;
        if (timNguyenAm(ds.back(), n, d, h))
        {
            if (n == goc)  { ds.back() = taoNguyenAm(dich, d, h); ghiLai(); return; }
            if (n == dich) { ds.back() = taoNguyenAm(goc, d, h); ds.push_back(c); ghiLai(); return; }
        }
    }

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
        for (int i = (int)ds.size() - 1; i >= (int)dauTu; i--)
        {
            if (!timNguyenAm(ds[i], n, d, h)) continue;
            if (n == 6 && i > (int)dauTu)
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
            if (!timNguyenAm(ds[i], n, d, h)) continue;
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
                int n = 0, d = 0; bool h = false;
                timNguyenAm(ds[idx], n, d, h);
                if (d != 0) dauHienTai = d;
            }
            if (dauMoi == 0 && dauHienTai == 0) { themUTF8(nhap, c); return; }
            if (dauMoi > 0 && dauHienTai == dauMoi)
            {
                for (size_t idx : viTriNA)
                {
                    int n = 0, d = 0; bool h = false;
                    timNguyenAm(ds[idx], n, d, h);
                    ds[idx] = taoNguyenAm(n, 0, h);
                }
                ds.push_back(c);
                ghiLai();
                return;
            }
            for (size_t idx : viTriNA)
            {
                int n = 0, d = 0; bool h = false;
                timNguyenAm(ds[idx], n, d, h);
                ds[idx] = taoNguyenAm(n, 0, h);
            }
            if (dauMoi > 0)
            {
                size_t chon = viTriNA[0];
                int coMu = -1;
                for (size_t k = 0; k < viTriNA.size(); k++)
                {
                    int n = 0, d = 0; bool h = false;
                    timNguyenAm(ds[viTriNA[k]], n, d, h);
                    if (n == 1 || n == 2 || n == 4 || n == 7 || n == 8 || n == 10)
                        coMu = (int)k;
                }
                if (coMu >= 0) chon = viTriNA[(size_t)coMu];
                else if (viTriNA.size() == 2)
                {
                    bool coPhuAmCuoi = (viTriNA.back() + 1 < ds.size());
                    chon = coPhuAmCuoi ? viTriNA[1] : viTriNA[0];
                }
                else if (viTriNA.size() >= 3)
                    chon = viTriNA[1];

                int n = 0, d = 0; bool h = false;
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
    if (coChua(loiNhac, "hoặc tên") || coChua(loiNhac, "họ tên") || coChua(loiNhac, "Họ tên"))
        return true;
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

// ============================================================
// 3. BỘ ĐỆM MÀN HÌNH (bắt cout) & KIỂU DỮ LIỆU ĐỒ HỌA
// ============================================================
class BoDemManHinh : public std::streambuf
{
public:
    string noiDung;
    unsigned long phienBan = 0;

protected:
    int overflow(int c) override
    {
        if (c != EOF) { noiDung += (char)c; phienBan++; }
        return c;
    }
    std::streamsize xsputn(const char *s, std::streamsize n) override
    {
        noiDung.append(s, (size_t)n);
        phienBan++;
        if (noiDung.size() > 96000)
            noiDung.erase(0, noiDung.size() - 64000);
        return n;
    }
};

struct HatNo { float x, y, vx, vy, song, tuoiTho, r; sf::Color mau; };
struct VongSong { float x, y, t; sf::Color mau; };
struct QuangNen { float x, y, r, pha; sf::Color mau; };

// Các icon vector vẽ bằng hình học SFML (không phụ thuộc emoji của font)
enum LoaiIcon
{
    IC_MAC_DINH,
    IC_DON_HANG,
    IC_THUC_DON,
    IC_KHAI_VI,
    IC_MON_CHINH,
    IC_DO_UONG,
    IC_TRANG_MIENG,
    IC_GIO_HANG,
    IC_KHACH_HANG,
    IC_NHAN_VIEN,
    IC_TAI_CHINH,
    IC_THONG_KE,
    IC_NHAT_KY,
    IC_THEM,
    IC_SUA,
    IC_XOA,
    IC_TIM_KIEM,
    IC_KHOA,
    IC_CHIA_KHOA,
    IC_DANG_XUAT,
    IC_QUAY_LAI,
    IC_TRANG_SAU,
    IC_TRANG_TRUOC,
    IC_XAC_NHAN,
    IC_TU_CHOI,
    IC_CANH_BAO,
    IC_THONG_TIN,
    IC_LUU,
    IC_HOP,
    IC_CHUONG
};

enum LoaiNut { NUT_THUONG, NUT_PRIMARY, NUT_NGUY_HIEM, NUT_DONG_Y, NUT_CHUYEN_TRANG };

struct Nut
{
    float x = 0, y = 0, w = 0, h = 0;
    string nhanGoc;
    string tieuDeSach;
    string badge;       // ví dụ "2 đơn chờ" tách ra làm pill nổi bật
    string so;          // số thứ tự "1", "2", "0"...
    vector<string> cot; // nếu nhanGoc có dấu '|' -> hiển thị dạng hàng bảng dữ liệu
    bool laHangBang = false;
    bool laCard = false; // hiển thị dạng thẻ dashboard lớn (menu không có nội dung phụ)
    LoaiNut loai = NUT_THUONG;
    LoaiIcon icon = IC_MAC_DINH;
    float hover = 0;
    float nhan_ = 0;
    float loe = 0;
    bool chua(float px, float py) const { return px >= x && px <= x + w && py >= y && py <= y + h; }
};

// ============================================================
// 4. MÔ HÌNH DỮ LIỆU ĐÃ PHÂN TÍCH TỪ NỘI DUNG COUT / noiDungPhu
// ============================================================
enum KieuNoiDung
{
    ND_RONG,
    ND_HERO_CHAO,
    ND_THUC_DON,      // Lưới thẻ món ăn
    ND_HO_SO_LIST,    // Lưới thẻ nhân viên
    ND_THONG_KE,      // KPI cards + biểu đồ thanh ngang
    ND_NHAT_KY,       // Dòng thời gian audit log
    ND_CHI_TIET,      // Thẻ chi tiết (đơn hàng, giao hàng + hóa đơn, món, KH, NV, GD, giỏ hàng)
    ND_THONG_BAO,     // Hộp thông báo ngắn (thành công / lỗi / cảnh báo)
    ND_VAN_BAN        // Văn bản fallback được tô màu đẹp
};

struct TheMon
{
    string stt;
    string ma;
    string ten;
    string nhom;
    string gia;
    string conLaiText;
    int soLuong = 0;
    string trangThai;
};

struct DongHoaDon
{
    string stt;
    string ten;
    string chiTiet; // "2 x 50.000"
    string thanhTien;
};

struct CapThongTin
{
    string nhan;
    string giaTri;
};

struct TheHoSo
{
    string ma;
    vector<CapThongTin> truong;
};

struct MucKPI
{
    string nhan;
    string giaTri;
    sf::Color mau;
    LoaiIcon icon;
};

struct MucBieuDo
{
    string ten;
    string giaTriHien;
    double giaTriSo = 0;
    sf::Color mau;
};

struct DongLog
{
    string thoiGian;
    string loai;
    string noiDung;
};

struct ThongDiep
{
    int mucDo = 0; // 0: ghi chú/thông tin, 1: thành công, 2: cảnh báo, 3: lỗi
    string noiDung;
};

struct DongVanBan
{
    sf::String chu;
    sf::Color mau;
    bool duongKe = false;
};

struct NoiDungDaPhanTich
{
    KieuNoiDung kieu = ND_RONG;
    string tieuDe;
    string phuDe;
    vector<string> chips; // Các pill tóm tắt trên thanh tiêu đề nội dung

    // ND_THUC_DON
    vector<TheMon> dsMon;

    // ND_CHI_TIET / ND_CHECKOUT
    string nhanChinh;      // ví dụ "Đặt online" hoặc "Tại quầy"
    string tieuDeChiTiet;
    string tieuDeBangMon;
    vector<CapThongTin> truong;
    vector<DongHoaDon> dsDongMon;
    string tongTien;
    vector<string> lichSuDon; // dùng cho chi tiết khách hàng
    vector<ThongDiep> dsThongDiep; // Mọi cảnh báo / lỗi / thông báo thành công / ghi chú đi kèm form
    string canhBaoNhap;            // Cảnh báo/lỗi mới nhất đang hiệu lực khi nhập lại dữ liệu

    // ND_HO_SO_LIST
    vector<TheHoSo> dsHoSo;

    // ND_THONG_KE
    vector<MucKPI> kpis;
    string tieuDeBieuDo;
    vector<MucBieuDo> bieuDo;
    string tieuDeCanhBao;
    vector<string> dsCanhBao;

    // ND_NHAT_KY
    vector<DongLog> logs;

    // ND_THONG_BAO (và mức độ cảnh báo cao nhất đang hiệu lực trên màn hình)
    int mucDoTB = 0; // 0: info, 1: success, 2: warning, 3: error
    vector<string> dongTB;

    // ND_VAN_BAN
    vector<DongVanBan> dongVB;
};

// ============================================================
// 5. TRẠNG THÁI TOÀN CỤC
// ============================================================
struct TrangThai
{
    sf::RenderWindow *cuaSo = nullptr;
    sf::View viewGoc;
    float heSoDPI = 1.0f; // Hệ số điểm ảnh thực tế (2.0 trên Retina macOS, 1.25/1.5/2.0 trên Windows HiDPI)

    sf::Font fontChu;
    sf::Font fontChuDam;
    sf::Font fontNut;
    sf::Font fontNutDam;
    bool coFontNut = false;
    bool coFontNutDam = false;
    bool coFontChuDam = false;

    unordered_map<uint64_t, float> cacheDoRong;

    // Đối tượng vẽ dùng chung (tránh cấp phát / giải phóng hàng vạn vector đỉnh trên Heap mỗi giây)
    sf::ConvexShape hinhBo{24};
    sf::ConvexShape hinhDaGiac;
    sf::CircleShape hinhTron{1.0f, 30};
    sf::RectangleShape hinhChuNhat;
    sf::VertexArray luoiCham;
    std::optional<sf::Text> chuDungChung;

    BoDemManHinh boDem;
    std::streambuf *coutCu = nullptr;

    sf::Clock dongHo;
    sf::Clock dongHoKhung;
    float t = 0, dt = 0;
    float tMo = 0;
    float tHoatDongCuoi = 0;
    float chuotX = -1000, chuotY = -1000;

    vector<QuangNen> quang;
    vector<HatNo> hat;
    vector<VongSong> vong;

    NoiDungDaPhanTich parsed;
    unsigned long phienBanDaDung = (unsigned long)-1;
    float cuon = 0, cuonDich = 0; // tính bằng pixel logic
    float doMemCuon = 22.0f;      // tốc độ bám cuộn (trackpad nhanh sát tay, lăn chuột mượt êm)
    float caoNoiDung = 0;
    float caoKhungCuon = 0;
    float yKhungCuon = Y_NOI_DUNG;
    float xKhungCuon = 30.0f;
    float wKhungCuon = RONG - 60.0f;
    bool dangKeoThanhCuon = false;
    float lechKeoThanhCuon = 0;

    float caoDongVB = 22;

    string tieuDeMan;
    float lac = 0;

    std::optional<sf::Cursor> troTay, troMuiTen, troChu;
    int loaiTroHienTai = -1;
};

TrangThai *g = nullptr;

const sf::View &layViewGoc(const sf::RenderWindow &cuaSo)
{
    return g ? g->viewGoc : cuaSo.getDefaultView();
}

void dongBoViewDPI(sf::RenderWindow &cuaSo)
{
    if (!g) return;
    sf::Vector2u sz = cuaSo.getSize();
    float dpiMoi = (sz.x > 0) ? max(1.0f, min(4.0f, (float)sz.x / (float)RONG)) : 1.0f;
    if (fabs(dpiMoi - g->heSoDPI) > 0.01f)
    {
        g->heSoDPI = dpiMoi;
        g->cacheDoRong.clear();
    }
    g->viewGoc = sf::View(rectF(0.0f, 0.0f, (float)RONG, (float)CAO));
    cuaSo.setView(g->viewGoc);
}

inline float lamTronPx(float v)
{
    float s = g ? g->heSoDPI : 1.0f;
    return std::round(v * s) / s;
}

void datConTro(int loai)
{
    if (!g || loai == g->loaiTroHienTai)
        return;
    g->loaiTroHienTai = loai;
    std::optional<sf::Cursor> &c = loai == 1 ? g->troTay : (loai == 2 ? g->troChu : g->troMuiTen);
    if (c) g->cuaSo->setMouseCursor(*c);
}

sf::String chuHienThi(const string &utf8, const sf::Font &font, bool boEmoji)
{
    sf::String kq;
    vector<uint32_t> ma = giaiMaUTF8(utf8);
    for (size_t i = 0; i < ma.size(); i++)
    {
        uint32_t c = ma[i];
        if (c == 27)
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
        if (boEmoji && (c >= 0x1F000 || (c >= 0x2600 && c <= 0x27BF) || (c >= 0x2B00 && c <= 0x2BFF) || (c >= 0x2300 && c <= 0x23FF)))
            continue;
        if (c < 0x80 || font.hasGlyph(c)) { kq += sf::String((KyTu32)c); continue; }
        if (boEmoji) continue;
        kq += sf::String((KyTu32)0x2022);
    }
    if (boEmoji)
    {
        sf::String gon;
        bool truocLaCach = true;
        for (size_t i = 0; i < kq.getSize(); i++)
        {
            bool laCach = (kq[i] == ' ');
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

// ============================================================
// 6. HÀM VẼ CƠ BẢN (Card, Pill, Gradient, Vector Icon, Avatar — tái sử dụng bộ đệm đỉnh, 0 cấp phát Heap/khung)
// ============================================================
void veHopBo(float x, float y, float w, float h, float r, sf::Color nen,
             sf::Color vien = sf::Color::Transparent, float doDayVien = 0)
{
    if (w <= 0 || h <= 0) return;
    if (r <= 0.5f && doDayVien <= 0.0f)
    {
        sf::RectangleShape &cn = g->hinhChuNhat;
        cn.setSize(V(w, h));
        cn.setOrigin(V(0.0f, 0.0f));
        datXoay(cn, 0.0f);
        cn.setPosition(V(x, y));
        cn.setFillColor(nen);
        cn.setOutlineThickness(0.0f);
        g->cuaSo->draw(cn);
        return;
    }
    r = max(0.0f, min(r, min(w, h) / 2.0f));
    const int soDiemMoiGoc = 6;
    sf::ConvexShape &hinh = g->hinhBo;
    if (hinh.getPointCount() != (size_t)(soDiemMoiGoc * 4))
        hinh.setPointCount(soDiemMoiGoc * 4);
    float tamX[4] = {x + w - r, x + r, x + r, x + w - r};
    float tamY[4] = {y + r, y + r, y + h - r, y + h - r};
    int k = 0;
    for (int goc = 0; goc < 4; goc++)
        for (int i = 0; i < soDiemMoiGoc; i++)
        {
            float a = (goc * 90 + 90.0f * i / (soDiemMoiGoc - 1)) * PI / 180.0f;
            hinh.setPoint(k++, V(tamX[goc] + r * cos(a), tamY[goc] - r * sin(a)));
        }
    hinh.setFillColor(nen);
    hinh.setOutlineThickness(doDayVien > 0 ? doDayVien : 0.0f);
    if (doDayVien > 0)
        hinh.setOutlineColor(vien);
    g->cuaSo->draw(hinh);
}

void veTron(float x, float y, float r, sf::Color mau, sf::Color vien = sf::Color::Transparent, float doDay = 0)
{
    if (r <= 0) return;
    sf::CircleShape &c = g->hinhTron;
    c.setRadius(r);
    c.setOrigin(V(r, r));
    c.setPosition(V(x, y));
    c.setFillColor(mau);
    c.setOutlineThickness(doDay > 0 ? doDay : 0.0f);
    if (doDay > 0)
        c.setOutlineColor(vien);
    g->cuaSo->draw(c);
}

void veChuNhat(float x, float y, float w, float h, sf::Color mau, float gocXoay = 0)
{
    sf::RectangleShape &r = g->hinhChuNhat;
    r.setSize(V(w, h));
    r.setFillColor(mau);
    r.setOutlineThickness(0.0f);
    if (gocXoay != 0)
    {
        r.setOrigin(V(w / 2, h / 2));
        r.setPosition(V(x, y));
        datXoay(r, gocXoay);
    }
    else
    {
        r.setOrigin(V(0.0f, 0.0f));
        datXoay(r, 0.0f);
        r.setPosition(V(x, y));
    }
    g->cuaSo->draw(r);
}

void veGradient(float x, float y, float w, float h, sf::Color tl, sf::Color tr, sf::Color bl, sf::Color br)
{
    sf::Vertex v[4] = {
        taoDinh(x, y, tl), taoDinh(x + w, y, tr),
        taoDinh(x, y + h, bl), taoDinh(x + w, y + h, br)
    };
    g->cuaSo->draw(v, 4, sf::PrimitiveType::TriangleStrip);
}

// Gom các cỡ chữ lẻ ít dùng (10, 17, 19, 21, 22, 24) về thang chuẩn nguyên để giảm số trang Texture glyph trong RAM
// mà vẫn giữ rasterize nguyên 1:1 sắc nét tuyệt đối trên Retina / HiDPI.
inline unsigned chuanHoaCoChu(unsigned co)
{
    if (co <= 11) return 11;
    if (co == 17 || co == 19) return 18;
    if (co == 21) return 20;
    if (co == 22 || co == 24) return 23;
    return co;
}

// Chọn đúng mặt chữ đậm gốc (native Bold font) thay vì sf::Text::Bold giả làm nhòe nét chữ nhỏ,
// đồng thời tránh nhân bản sf::Font khi fontNut dùng chung với fontChu.
const sf::Font &chonFontThucTe(const sf::Font &font, bool dam, bool &dungBoldGia)
{
    dungBoldGia = false;
    if (!g)
        return font;
    const sf::Font &goc = (&font == &g->fontNut && !g->coFontNut) ? g->fontChu : font;
    if (!dam)
        return goc;
    if (&goc == &g->fontNut && g->coFontNutDam)
        return g->fontNutDam;
    if (&goc == &g->fontChu && g->coFontChuDam)
        return g->fontChuDam;
    dungBoldGia = true;
    return goc;
}

sf::Text &chuanBiChuSieuNet(const sf::Font &font, const sf::String &s, unsigned co, bool dam)
{
    co = chuanHoaCoChu(co);
    float dpi = g ? g->heSoDPI : 1.0f;
    unsigned coThat = max(1u, (unsigned)std::lround((float)co * dpi));
    bool dungBoldGia = false;
    const sf::Font &fThuc = chonFontThucTe(font, dam, dungBoldGia);

    if (!g->chuDungChung)
        g->chuDungChung.emplace(fThuc, s, coThat);
    else
    {
        sf::Text &t = *g->chuDungChung;
        if (&t.getFont() != &fThuc) t.setFont(fThuc);
        if (t.getCharacterSize() != coThat) t.setCharacterSize(coThat);
        t.setString(s);
    }

    sf::Text &t = *g->chuDungChung;
    uint32_t kieu = dungBoldGia ? sf::Text::Bold : sf::Text::Regular;
    if (t.getStyle() != kieu)
        t.setStyle(kieu);
    float tiLe = (fabs(dpi - 1.0f) > 0.001f) ? (1.0f / dpi) : 1.0f;
    t.setScale(V(tiLe, tiLe));
    return t;
}

uint64_t bamChuoiSF(const sf::Font *f, unsigned co, bool dam, const sf::String &s)
{
    uint64_t h = 14695981039346656037ULL;
    auto tron = [&](uint64_t v) { h ^= v; h *= 1099511628211ULL; };
    tron((uint64_t)(uintptr_t)f);
    tron((uint64_t)co);
    tron(dam ? 1ULL : 0ULL);
    for (size_t i = 0; i < s.getSize(); i++)
        tron((uint64_t)s[i]);
    return h;
}

float doRong(const sf::Font &font, const sf::String &s, unsigned co, bool dam = false)
{
    if (s.isEmpty()) return 0.0f;
    co = chuanHoaCoChu(co);
    if (g)
    {
        uint64_t key = bamChuoiSF(&font, co, dam, s);
        auto it = g->cacheDoRong.find(key);
        if (it != g->cacheDoRong.end())
            return it->second;
        if (g->cacheDoRong.size() > 2048)
            g->cacheDoRong.clear();
        sf::Text &t = chuanBiChuSieuNet(font, s, co, dam);
        float w = rongChu(t) / g->heSoDPI;
        g->cacheDoRong.emplace(key, w);
        return w;
    }
    sf::Text t = taoChu(font, s, co);
    if (dam) t.setStyle(sf::Text::Bold);
    return rongChu(t);
}

float veChu(const sf::Font &font, const sf::String &s, unsigned co, float x, float y, sf::Color mau,
            bool dam = false)
{
    if (s.isEmpty()) return 0.0f;
    sf::Text &t = chuanBiChuSieuNet(font, s, co, dam);
    t.setFillColor(mau);
    t.setPosition(V(lamTronPx(x), lamTronPx(y)));
    g->cuaSo->draw(t);
    return rongChu(t) / (g ? g->heSoDPI : 1.0f);
}

sf::String catChoVua(const sf::Font &font, sf::String s, unsigned co, float rongToiDa, bool dam = false)
{
    if (rongToiDa <= 10) return sf::String();
    if (doRong(font, s, co, dam) <= rongToiDa)
        return s;
    sf::String baCham = sf::String((KyTu32)0x2026);
    while (s.getSize() > 1 && doRong(font, s + baCham, co, dam) > rongToiDa)
        s.erase(s.getSize() - 1);
    return s + baCham;
}

vector<sf::String> ngatDongChoVua(const sf::Font &font, const sf::String &text, unsigned co,
                                  float rongToiDa, int toiDaDong, bool dam = false)
{
    vector<sf::String> ketQua;
    if (text.isEmpty() || rongToiDa <= 20) return ketQua;

    sf::String dong;
    sf::String tu;
    auto dayTu = [&]()
    {
        if (tu.isEmpty()) return;
        sf::String thu = dong.isEmpty() ? tu : (dong + " " + tu);
        if (doRong(font, thu, co, dam) <= rongToiDa)
        {
            dong = thu;
        }
        else
        {
            if (!dong.isEmpty()) ketQua.push_back(dong);
            dong = tu;
        }
        tu.clear();
    };

    for (size_t i = 0; i < text.getSize(); i++)
    {
        if (text[i] == ' ') dayTu();
        else tu += text[i];
    }
    dayTu();
    if (!dong.isEmpty()) ketQua.push_back(dong);

    if (toiDaDong > 0 && (int)ketQua.size() > toiDaDong)
    {
        ketQua.resize((size_t)toiDaDong);
        ketQua.back() = catChoVua(font, ketQua.back() + sf::String((KyTu32)0x2026), co, rongToiDa, dam);
    }
    return ketQua;
}

// Vẽ Pill/Badge bo tròn (ví dụ: trạng thái, mã món, nhóm món) và trả về chiều rộng
float vePill(float x, float y, const string &text, sf::Color mauChu, sf::Color mauNen,
             unsigned co = 12, bool dam = true, float alpha = 1.0f, float padX = 10.0f, float cao = 22.0f)
{
    sf::String s = chuHienThi(text, g->fontNut, true);
    float w = doRong(g->fontNut, s, co, dam) + padX * 2.0f;
    veHopBo(x, y, w, cao, cao * 0.5f, doTrong(mauNen, alpha), doTrong(mauChu, 0.35f * alpha), 1.0f);
    veChu(g->fontNut, s, co, x + padX, y + (cao - co * 1.28f) * 0.5f - 1.0f, doTrong(mauChu, alpha), dam);
    return w;
}

// Vẽ thẻ kính mờ có bóng đổ và vệt sáng mảnh phía trên (web-card feel)
void veTheKinh(float x, float y, float w, float h, float r, sf::Color nen,
               sf::Color vien, float alpha = 1.0f, bool bong = true, sf::Color nhanTren = sf::Color::Transparent)
{
    if (bong)
        veHopBo(x + 2, y + 6, w, h, r, sf::Color(0, 0, 0, (uint8_t)(85 * alpha)));
    veHopBo(x, y, w, h, r, doTrong(nen, alpha), doTrong(vien, alpha), 1.0f);
    // Phản sáng nhẹ ở mép trên thẻ
    veHopBo(x + r * 0.7f, y + 1.0f, max(0.0f, w - r * 1.4f), 1.5f, 1.0f,
            sf::Color(255, 255, 255, (uint8_t)(28 * alpha)));
    if (nhanTren.a > 0)
        veHopBo(x + 14, y, max(0.0f, w - 28), 3.0f, 1.5f, doTrong(nhanTren, alpha));
}

// Màu đặc trưng cho từng nhóm món
sf::Color mauNhomMon(const string &nhom)
{
    if (coChua(nhom, "Khai vị")) return sf::Color(52, 211, 153);     // xanh lá tươi
    if (coChua(nhom, "Món chính")) return sf::Color(245, 158, 11);   // vàng cam ẩm thực
    if (coChua(nhom, "Đồ uống")) return sf::Color(56, 189, 248);     // xanh nước mát
    if (coChua(nhom, "Tráng miệng")) return sf::Color(244, 114, 182);// hồng ngọt
    return MAU_PURPLE;
}

LoaiIcon iconNhomMon(const string &nhom)
{
    if (coChua(nhom, "Khai vị")) return IC_KHAI_VI;
    if (coChua(nhom, "Món chính")) return IC_MON_CHINH;
    if (coChua(nhom, "Đồ uống")) return IC_DO_UONG;
    if (coChua(nhom, "Tráng miệng")) return IC_TRANG_MIENG;
    return IC_THUC_DON;
}

// Màu pill theo chuỗi trạng thái bất kỳ
sf::Color mauTrangThai(const string &tt)
{
    if (coChua(tt, "Chờ") || coChua(tt, "Tạm hết") || coChua(tt, "Sắp hết")) return MAU_WARNING;
    if (coChua(tt, "Đã thanh toán") || coChua(tt, "Đang bán") || coChua(tt, "bình thường") || coChua(tt, "hoạt động"))
        return MAU_SUCCESS;
    if (coChua(tt, "Đã xác nhận")) return MAU_INFO;
    if (coChua(tt, "từ chối") || coChua(tt, "Đã hủy") || coChua(tt, "khóa") || coChua(tt, "HẾT") || coChua(tt, "Ngừng"))
        return MAU_DANGER;
    if (coChua(tt, "QUẢN LÝ") || coChua(tt, "Quản lý")) return MAU_ACCENT;
    if (coChua(tt, "PHỤC VỤ") || coChua(tt, "Phục vụ")) return MAU_INFO;
    if (coChua(tt, "KHÁCH")) return MAU_SUCCESS;
    if (coChua(tt, "Đặt online")) return MAU_PURPLE;
    if (coChua(tt, "Tại quầy")) return MAU_ACCENT;
    if (tt == "Thu") return MAU_SUCCESS;
    if (tt == "Chi") return MAU_DANGER;
    return MAU_MUTED;
}

// Vẽ logo nhà hàng (nắp chuông cloche + làn khói ấm)
void veLogoCloche(float cx, float cy, float s, sf::Color mau, float alpha = 1.0f)
{
    // Hơi nóng bay lên
    for (int i = -1; i <= 1; i++)
    {
        float wave = sin(g->t * 2.8f + i * 1.4f) * s * 0.08f;
        veHopBo(cx + i * s * 0.24f + wave - s * 0.03f, cy - s * 0.62f - (i == 0 ? s * 0.1f : 0),
                s * 0.06f, s * 0.2f, s * 0.03f, doTrong(mau, 0.65f * alpha));
    }
    // Núm tròn đỉnh nắp
    veTron(cx, cy - s * 0.28f, s * 0.11f, doTrong(mau, alpha));
    // Vòm nắp bán nguyệt
    sf::ConvexShape &vom = g->hinhDaGiac;
    const int n = 16;
    vom.setPointCount(n + 1);
    for (int i = 0; i <= n; i++)
    {
        float a = PI * i / n;
        vom.setPoint(i, V(cx + cos(a) * s * 0.54f, cy + s * 0.18f - sin(a) * s * 0.44f));
    }
    vom.setFillColor(doTrong(mau, alpha));
    vom.setOutlineThickness(0.0f);
    g->cuaSo->draw(vom);
    // Phản sáng trên vòm
    veTron(cx - s * 0.18f, cy - s * 0.02f, s * 0.12f, sf::Color(255, 255, 255, (uint8_t)(55 * alpha)));
    // Đế đĩa
    veHopBo(cx - s * 0.64f, cy + s * 0.21f, s * 1.28f, s * 0.11f, s * 0.055f, doTrong(mau, 0.95f * alpha));
}

// Vẽ bộ icon vector sắc nét ở tâm (cx, cy), bán kính r
void veIcon(LoaiIcon loai, float cx, float cy, float r, sf::Color mau, float alpha = 1.0f)
{
    sf::Color c = doTrong(mau, alpha);
    sf::Color cDim = doTrong(mau, 0.45f * alpha);
    switch (loai)
    {
    case IC_KHAI_VI: // Bát salad + 2 lá xanh
        veTron(cx - r * 0.26f, cy - r * 0.22f, r * 0.28f, cDim);
        veTron(cx + r * 0.22f, cy - r * 0.26f, r * 0.24f, c);
        {
            sf::ConvexShape &bat = g->hinhDaGiac;
            bat.setPointCount(12);
            for (int i = 0; i < 12; i++)
            {
                float a = PI + PI * i / 11.0f;
                bat.setPoint(i, V(cx + cos(a) * r * 0.72f, cy + r * 0.05f - sin(a) * r * 0.56f));
            }
            bat.setFillColor(c);
            bat.setOutlineThickness(0.0f);
            g->cuaSo->draw(bat);
        }
        veHopBo(cx - r * 0.35f, cy + r * 0.56f, r * 0.7f, r * 0.12f, r * 0.06f, c);
        break;

    case IC_MON_CHINH: // Đĩa nóng nắp cloche
        veLogoCloche(cx, cy + r * 0.14f, r * 1.15f, mau, alpha);
        break;

    case IC_DO_UONG: // Ly trà sữa / đồ uống có ống hút
        veChuNhat(cx + r * 0.18f, cy - r * 0.38f, r * 0.12f, r * 0.75f, c, 22);
        {
            sf::ConvexShape &ly = g->hinhDaGiac;
            ly.setPointCount(4);
            ly.setPoint(0, V(cx - r * 0.46f, cy - r * 0.25f));
            ly.setPoint(1, V(cx + r * 0.46f, cy - r * 0.25f));
            ly.setPoint(2, V(cx + r * 0.32f, cy + r * 0.65f));
            ly.setPoint(3, V(cx - r * 0.32f, cy + r * 0.65f));
            ly.setFillColor(cDim);
            ly.setOutlineColor(c);
            ly.setOutlineThickness(max(1.2f, r * 0.1f));
            g->cuaSo->draw(ly);
        }
        veHopBo(cx - r * 0.52f, cy - r * 0.32f, r * 1.04f, r * 0.14f, r * 0.06f, c);
        // Viên đá / trân châu
        veTron(cx - r * 0.14f, cy + r * 0.42f, r * 0.09f, c);
        veTron(cx + r * 0.12f, cy + r * 0.45f, r * 0.09f, c);
        veTron(cx, cy + r * 0.25f, r * 0.08f, c);
        break;

    case IC_TRANG_MIENG: // Miếng bánh kem + cherry
        veHopBo(cx - r * 0.58f, cy - r * 0.08f, r * 1.16f, r * 0.66f, r * 0.14f, cDim, c, max(1.2f, r * 0.09f));
        veHopBo(cx - r * 0.58f, cy + r * 0.18f, r * 1.16f, r * 0.14f, 0, c);
        veHopBo(cx - r * 0.58f, cy - r * 0.14f, r * 1.16f, r * 0.22f, r * 0.1f, c);
        veTron(cx, cy - r * 0.34f, r * 0.2f, c);
        break;

    case IC_DON_HANG: // Tờ hóa đơn
        veHopBo(cx - r * 0.48f, cy - r * 0.64f, r * 0.96f, r * 1.28f, r * 0.14f, cDim, c, max(1.2f, r * 0.1f));
        veHopBo(cx - r * 0.28f, cy - r * 0.34f, r * 0.56f, r * 0.11f, r * 0.05f, c);
        veHopBo(cx - r * 0.28f, cy - r * 0.06f, r * 0.56f, r * 0.11f, r * 0.05f, c);
        veHopBo(cx - r * 0.28f, cy + r * 0.22f, r * 0.36f, r * 0.11f, r * 0.05f, c);
        break;

    case IC_GIO_HANG: // Xe đẩy siêu thị
        veHopBo(cx - r * 0.62f, cy - r * 0.5f, r * 0.22f, r * 0.12f, r * 0.05f, c);
        {
            sf::ConvexShape &gio = g->hinhDaGiac;
            gio.setPointCount(4);
            gio.setPoint(0, V(cx - r * 0.46f, cy - r * 0.36f));
            gio.setPoint(1, V(cx + r * 0.58f, cy - r * 0.36f));
            gio.setPoint(2, V(cx + r * 0.42f, cy + r * 0.24f));
            gio.setPoint(3, V(cx - r * 0.32f, cy + r * 0.24f));
            gio.setFillColor(cDim);
            gio.setOutlineColor(c);
            gio.setOutlineThickness(max(1.2f, r * 0.1f));
            g->cuaSo->draw(gio);
        }
        veTron(cx - r * 0.2f, cy + r * 0.5f, r * 0.14f, c);
        veTron(cx + r * 0.32f, cy + r * 0.5f, r * 0.14f, c);
        break;

    case IC_KHACH_HANG:
    case IC_NHAN_VIEN: // Avatar người
        veTron(cx, cy - r * 0.26f, r * 0.3f, c);
        {
            sf::ConvexShape &vai = g->hinhDaGiac;
            vai.setPointCount(12);
            for (int i = 0; i < 12; i++)
            {
                float a = PI * i / 11.0f;
                vai.setPoint(i, V(cx + cos(a) * r * 0.6f, cy + r * 0.6f - sin(a) * r * 0.46f));
            }
            vai.setFillColor(loai == IC_NHAN_VIEN ? c : cDim);
            vai.setOutlineColor(c);
            vai.setOutlineThickness(max(1.0f, r * 0.08f));
            g->cuaSo->draw(vai);
        }
        break;

    case IC_TAI_CHINH: // Ví / đồng xu
        veHopBo(cx - r * 0.6f, cy - r * 0.44f, r * 1.2f, r * 0.88f, r * 0.18f, cDim, c, max(1.2f, r * 0.1f));
        veHopBo(cx + r * 0.08f, cy - r * 0.16f, r * 0.58f, r * 0.32f, r * 0.12f, c);
        veTron(cx + r * 0.26f, cy, r * 0.08f, sf::Color(20, 24, 38, (uint8_t)(220 * alpha)));
        break;

    case IC_THONG_KE: // 3 cột biểu đồ
        veHopBo(cx - r * 0.54f, cy + r * 0.05f, r * 0.26f, r * 0.52f, r * 0.06f, cDim);
        veHopBo(cx - r * 0.13f, cy - r * 0.48f, r * 0.26f, r * 1.05f, r * 0.06f, c);
        veHopBo(cx + r * 0.28f, cy - r * 0.18f, r * 0.26f, r * 0.75f, r * 0.06f, doTrong(mau, 0.75f * alpha));
        break;

    case IC_NHAT_KY: // Đồng hồ
        veTron(cx, cy, r * 0.62f, cDim, c, max(1.2f, r * 0.11f));
        veHopBo(cx - r * 0.06f, cy - r * 0.36f, r * 0.12f, r * 0.4f, r * 0.05f, c);
        veHopBo(cx - r * 0.04f, cy - r * 0.05f, r * 0.34f, r * 0.11f, r * 0.05f, c);
        break;

    case IC_THEM: // Dấu cộng
        veHopBo(cx - r * 0.5f, cy - r * 0.12f, r, r * 0.24f, r * 0.1f, c);
        veHopBo(cx - r * 0.12f, cy - r * 0.5f, r * 0.24f, r, r * 0.1f, c);
        break;

    case IC_SUA: // Bút chì chéo
        veChuNhat(cx, cy, r * 1.1f, r * 0.3f, c, -45);
        veTron(cx - r * 0.42f, cy + r * 0.42f, r * 0.11f, cDim);
        break;

    case IC_XOA: // Thùng rác
        veHopBo(cx - r * 0.52f, cy - r * 0.42f, r * 1.04f, r * 0.14f, r * 0.06f, c);
        veHopBo(cx - r * 0.22f, cy - r * 0.58f, r * 0.44f, r * 0.14f, r * 0.06f, c);
        veHopBo(cx - r * 0.4f, cy - r * 0.22f, r * 0.8f, r * 0.82f, r * 0.12f, cDim, c, max(1.2f, r * 0.09f));
        break;

    case IC_TIM_KIEM: // Kính lúp
        veTron(cx - r * 0.12f, cy - r * 0.12f, r * 0.42f, sf::Color::Transparent, c, max(1.6f, r * 0.14f));
        veChuNhat(cx + r * 0.34f, cy + r * 0.34f, r * 0.48f, r * 0.16f, c, 45);
        break;

    case IC_KHOA: // Ổ khóa
        veTron(cx, cy - r * 0.26f, r * 0.3f, sf::Color::Transparent, c, max(1.6f, r * 0.14f));
        veHopBo(cx - r * 0.48f, cy - r * 0.12f, r * 0.96f, r * 0.72f, r * 0.14f, c);
        veTron(cx, cy + r * 0.22f, r * 0.1f, sf::Color(20, 24, 38, (uint8_t)(220 * alpha)));
        break;

    case IC_CHIA_KHOA: // Chìa khóa
        veTron(cx - r * 0.32f, cy, r * 0.28f, sf::Color::Transparent, c, max(1.6f, r * 0.14f));
        veHopBo(cx - r * 0.06f, cy - r * 0.08f, r * 0.68f, r * 0.16f, r * 0.06f, c);
        veHopBo(cx + r * 0.32f, cy + r * 0.04f, r * 0.12f, r * 0.24f, r * 0.04f, c);
        veHopBo(cx + r * 0.5f, cy + r * 0.04f, r * 0.12f, r * 0.18f, r * 0.04f, c);
        break;

    case IC_XAC_NHAN: // Dấu tích
        veChuNhat(cx - r * 0.22f, cy + r * 0.14f, r * 0.44f, r * 0.18f, c, 45);
        veChuNhat(cx + r * 0.16f, cy - r * 0.04f, r * 0.86f, r * 0.18f, c, -45);
        break;

    case IC_TU_CHOI: // Dấu X
        veChuNhat(cx, cy, r * 1.0f, r * 0.18f, c, 45);
        veChuNhat(cx, cy, r * 1.0f, r * 0.18f, c, -45);
        break;

    case IC_CANH_BAO: // Tam giác cảnh báo
        {
            sf::ConvexShape &tg = g->hinhDaGiac;
            tg.setPointCount(3);
            tg.setPoint(0, V(cx, cy - r * 0.62f));
            tg.setPoint(1, V(cx + r * 0.68f, cy + r * 0.52f));
            tg.setPoint(2, V(cx - r * 0.68f, cy + r * 0.52f));
            tg.setFillColor(cDim);
            tg.setOutlineColor(c);
            tg.setOutlineThickness(max(1.5f, r * 0.12f));
            g->cuaSo->draw(tg);
        }
        veHopBo(cx - r * 0.07f, cy - r * 0.2f, r * 0.14f, r * 0.36f, r * 0.05f, c);
        veTron(cx, cy + r * 0.32f, r * 0.08f, c);
        break;

    case IC_DANG_XUAT:
    case IC_QUAY_LAI:
    case IC_TRANG_TRUOC: // Mũi tên trái
        veHopBo(cx - r * 0.38f, cy - r * 0.09f, r * 0.88f, r * 0.18f, r * 0.08f, c);
        veChuNhat(cx - r * 0.26f, cy - r * 0.18f, r * 0.48f, r * 0.17f, c, -45);
        veChuNhat(cx - r * 0.26f, cy + r * 0.18f, r * 0.48f, r * 0.17f, c, 45);
        break;

    case IC_TRANG_SAU: // Mũi tên phải
        veHopBo(cx - r * 0.5f, cy - r * 0.09f, r * 0.88f, r * 0.18f, r * 0.08f, c);
        veChuNhat(cx + r * 0.26f, cy - r * 0.18f, r * 0.48f, r * 0.17f, c, 45);
        veChuNhat(cx + r * 0.26f, cy + r * 0.18f, r * 0.48f, r * 0.17f, c, -45);
        break;

    case IC_LUU: // Đĩa lưu
        veHopBo(cx - r * 0.54f, cy - r * 0.54f, r * 1.08f, r * 1.08f, r * 0.16f, cDim, c, max(1.2f, r * 0.1f));
        veHopBo(cx - r * 0.28f, cy - r * 0.54f, r * 0.56f, r * 0.34f, r * 0.06f, c);
        veHopBo(cx - r * 0.32f, cy + r * 0.12f, r * 0.64f, r * 0.32f, r * 0.06f, c);
        break;

    case IC_HOP: // Hộp đơn hàng
        veHopBo(cx - r * 0.56f, cy - r * 0.42f, r * 1.12f, r * 0.92f, r * 0.14f, cDim, c, max(1.2f, r * 0.1f));
        veHopBo(cx - r * 0.56f, cy - r * 0.16f, r * 1.12f, r * 0.12f, 0, c);
        veHopBo(cx - r * 0.14f, cy - r * 0.42f, r * 0.28f, r * 0.34f, 0, c);
        break;

    case IC_CHUONG: // Chuông thông báo
        veTron(cx, cy - r * 0.06f, r * 0.42f, c);
        veHopBo(cx - r * 0.56f, cy + r * 0.2f, r * 1.12f, r * 0.16f, r * 0.08f, c);
        veTron(cx, cy + r * 0.46f, r * 0.14f, c);
        break;

    case IC_THONG_TIN: // Chữ i
        veTron(cx, cy, r * 0.6f, cDim, c, max(1.2f, r * 0.1f));
        veTron(cx, cy - r * 0.28f, r * 0.09f, c);
        veHopBo(cx - r * 0.08f, cy - r * 0.08f, r * 0.16f, r * 0.42f, r * 0.06f, c);
        break;

    default: // Chấm tròn nhấn + đĩa nhỏ
        veLogoCloche(cx, cy + r * 0.1f, r * 1.05f, mau, alpha);
        break;
    }
}

LoaiIcon doanIconTuChu(const string &chu)
{
    if (coChua(chu, "Đăng xuất") || coChua(chu, "Thoát")) return IC_DANG_XUAT;
    if (coChua(chu, "Quay lại") || coChua(chu, "Hủy bỏ")) return IC_QUAY_LAI;
    if (coChua(chu, "Trang sau")) return IC_TRANG_SAU;
    if (coChua(chu, "Trang trước")) return IC_TRANG_TRUOC;
    if (coChua(chu, "Giỏ hàng")) return IC_GIO_HANG;
    if (coChua(chu, "Thêm") || coChua(chu, "Tạo đơn") || coChua(chu, "Nhập thêm") || coChua(chu, "Đăng ký")) return IC_THEM;
    if (coChua(chu, "Sửa") || coChua(chu, "Cập nhật") || coChua(chu, "Đổi ")) return IC_SUA;
    if (coChua(chu, "Xóa") || coChua(chu, "Hủy đơn")) return IC_XOA;
    if (coChua(chu, "Tìm")) return IC_TIM_KIEM;
    if (coChua(chu, "Thống kê") || coChua(chu, "báo cáo") || coChua(chu, "Báo cáo")) return IC_THONG_KE;
    if (coChua(chu, "tài chính") || coChua(chu, "thu chi") || coChua(chu, "Thu") || coChua(chu, "Chi") || coChua(chu, "thanh toán")) return IC_TAI_CHINH;
    if (coChua(chu, "Nhật ký") || coChua(chu, "Lịch sử")) return IC_NHAT_KY;
    if (coChua(chu, "khách hàng") || coChua(chu, "Khách hàng") || coChua(chu, "Thông tin tài khoản")) return IC_KHACH_HANG;
    if (coChua(chu, "nhân viên") || coChua(chu, "Nhân viên")) return IC_NHAN_VIEN;
    if (coChua(chu, "mật khẩu") || coChua(chu, "Đăng nhập") || coChua(chu, "tài khoản đăng nhập")) return IC_CHIA_KHOA;
    if (coChua(chu, "Khóa") || coChua(chu, "khóa")) return IC_KHOA;
    if (coChua(chu, "Khai vị")) return IC_KHAI_VI;
    if (coChua(chu, "Món chính")) return IC_MON_CHINH;
    if (coChua(chu, "Đồ uống")) return IC_DO_UONG;
    if (coChua(chu, "Tráng miệng")) return IC_TRANG_MIENG;
    if (coChua(chu, "thực đơn") || coChua(chu, "Thực đơn") || coChua(chu, "món")) return IC_THUC_DON;
    if (coChua(chu, "chờ xác nhận") || coChua(chu, "Chờ quản lý")) return IC_CHUONG;
    if (coChua(chu, "Đơn hàng của tôi") || coChua(chu, "đặt hàng")) return IC_HOP;
    if (coChua(chu, "đơn") || coChua(chu, "Đơn")) return IC_DON_HANG;
    if (coChua(chu, "Xác nhận") || coChua(chu, "Hoàn tất") || chu == "Có") return IC_XAC_NHAN;
    if (coChua(chu, "Từ chối") || chu == "Không") return IC_TU_CHOI;
    if (coChua(chu, "Lưu") || coChua(chu, "Xuất")) return IC_LUU;
    return IC_MAC_DINH;
}

// ============================================================
// 7. BỘ PHÂN TÍCH NỘI DUNG TỰ ĐỘNG (COUT -> THẺ WEB ĐẸP)
// ============================================================
string doanTieuDeTho(const string &raw)
{
    vector<string> dong = tachDong(raw);
    for (const string &d : dong)
    {
        if (laDuongKe(d)) continue;
        string rt = catKhoangTrang(d);
        // Không lấy dòng lỗi / cảnh báo làm tiêu đề thanh trên của form
        if (rt.rfind("❌", 0) == 0 || rt.rfind("✗", 0) == 0 || rt.rfind("⚠", 0) == 0)
            continue;
        string s = lamSachUTF8(d, true);
        if (!s.empty())
            return s;
    }
    return "";
}

// Tìm dấu ':' phân cách Nhãn : Giá trị nằm NGOÀI ngoặc tròn (...) để không cắt nhầm "(VD: NV002): NV001"
size_t timDauHaiChamNgoaiNgoac(const string &s)
{
    int capNgoac = 0;
    for (size_t i = 0; i < s.size(); i++)
    {
        if (s[i] == '(') capNgoac++;
        else if (s[i] == ')' && capNgoac > 0) capNgoac--;
        else if (s[i] == ':' && capNgoac == 0) return i;
    }
    return string::npos;
}

// Rút gọn phần gợi ý trong ngoặc ở nhãn nhập liệu, ví dụ "Mã nhân viên (VD: NV002)" -> "Mã nhân viên"
string rutGonNhanTruong(const string &nhanGoc)
{
    size_t mo = nhanGoc.find('(');
    if (mo != string::npos && mo >= 3)
    {
        string truoc = catKhoangTrang(nhanGoc.substr(0, mo));
        if (!truoc.empty())
            return truoc;
    }
    return nhanGoc;
}

// Kiểm tra xem dòng raw có bắt đầu bằng ký hiệu cảnh báo / lỗi / thành công tường minh hay không
bool phanLoaiDongThongDiepDauDong(const string &rawLine, const string &sachLine, int &mucDoOut)
{
    string rt = catKhoangTrang(rawLine);
    if (rt.empty() || sachLine.empty())
        return false;

    // 1. Dòng bắt đầu bằng icon lỗi (❌, ✗, ✘, ⛔, 🚫)
    if (rt.rfind("❌", 0) == 0 || rt.rfind("✗", 0) == 0 || rt.rfind("✘", 0) == 0 ||
        rt.rfind("⛔", 0) == 0 || rt.rfind("🚫", 0) == 0)
    {
        mucDoOut = 3;
        return true;
    }
    // 2. Dòng bắt đầu bằng icon cảnh báo (⚠)
    if (rt.rfind("⚠", 0) == 0)
    {
        mucDoOut = 2;
        return true;
    }
    // 3. Dòng bắt đầu bằng icon thành công (✅, ✓) — trừ 2 trường thông tin "✓ Xin chào:" và "✓ Vai trò:"
    if (rt.rfind("✅", 0) == 0 || rt.rfind("✓", 0) == 0)
    {
        if (coChua(sachLine, "Xin chào:") || coChua(sachLine, "Vai trò:"))
            return false;
        mucDoOut = 1;
        return true;
    }
    if (rt.rfind("👋", 0) == 0)
    {
        mucDoOut = 0;
        return true;
    }

    // 4. Các câu thông báo không có dấu ':' ngoài ngoặc
    if (timDauHaiChamNgoaiNgoac(sachLine) == string::npos)
    {
        if (coChua(sachLine, "Sai tên đăng nhập") || coChua(sachLine, "đã tồn tại") ||
            coChua(sachLine, "Mật khẩu phải có") || coChua(sachLine, "Không tìm thấy") ||
            coChua(sachLine, "Không thể") || coChua(sachLine, "không khớp") ||
            coChua(sachLine, "không đúng") || coChua(sachLine, "Có lỗi"))
        {
            mucDoOut = 3;
            return true;
        }
        if (coChua(sachLine, "Không được để trống") || coChua(sachLine, "Không được chứa") ||
            coChua(sachLine, "vui lòng nhập lại") || coChua(sachLine, "phải gồm đúng 10 chữ số") ||
            coChua(sachLine, "Ngày phải có dạng") || coChua(sachLine, "chưa có tài khoản") ||
            coChua(sachLine, "chưa có quyền đăng nhập") || coChua(sachLine, "Đơn chưa có món") ||
            coChua(sachLine, "Không có đơn hàng") || coChua(sachLine, "Chưa có khách hàng") ||
            coChua(sachLine, "Giỏ hàng đang trống") || coChua(sachLine, "đang trống") ||
            coChua(sachLine, "Không có món nào") || coChua(sachLine, "chưa có đơn hàng") ||
            coChua(sachLine, "Hiện không còn món nào"))
        {
            mucDoOut = 2;
            return true;
        }
        if (coChua(sachLine, "thành công") || coChua(sachLine, "Thành công") ||
            coChua(sachLine, "Đã xác nhận") || coChua(sachLine, "Đã từ chối") ||
            coChua(sachLine, "Đã cập nhật") || coChua(sachLine, "Đã lưu") ||
            coChua(sachLine, "Đã tạo đơn") || coChua(sachLine, "Đã xóa") ||
            coChua(sachLine, "Đã khóa") || coChua(sachLine, "Đã mở khóa") ||
            coChua(sachLine, "Đã bật") || coChua(sachLine, "Đã tắt"))
        {
            mucDoOut = 1;
            return true;
        }
    }
    return false;
}

NoiDungDaPhanTich phanTichNoiDung(const string &raw)
{
    NoiDungDaPhanTich kq;
    vector<string> dongRaw = tachDong(raw);

    // Bỏ dòng trống đầu/cuối
    while (!dongRaw.empty() && lamSachUTF8(dongRaw.front(), false).empty()) dongRaw.erase(dongRaw.begin());
    while (!dongRaw.empty() && lamSachUTF8(dongRaw.back(), false).empty()) dongRaw.pop_back();
    if (dongRaw.empty())
        return kq;

    // 1. Màn hình chào / đăng nhập
    if (coChua(raw, "HỆ THỐNG QUẢN LÝ NHÀ HÀNG") && coChua(raw, "CHÀO MỪNG"))
    {
        kq.kieu = ND_HERO_CHAO;
        kq.tieuDe = "HỆ THỐNG QUẢN LÝ NHÀ HÀNG";
        kq.phuDe = "Quản lý thực đơn • Đặt món online • Điều phối đơn • Tài chính";
        return kq;
    }

    // 2. Danh sách thực đơn / kết quả tìm kiếm món (pattern "[1] MA | TEN")
    if (coChua(raw, "THỰC ĐƠN — Nhóm:") || coChua(raw, "KẾT QUẢ TÌM KIẾM \""))
    {
        for (size_t i = 0; i < dongRaw.size(); i++)
        {
            string s = lamSachUTF8(dongRaw[i], true);
            if (s.empty() || laDuongKe(dongRaw[i])) continue;

            if (coChua(s, "THỰC ĐƠN") || coChua(s, "KẾT QUẢ TÌM KIẾM"))
            {
                vector<string> phan = tachChuoi(s, '|');
                if (!phan.empty())
                {
                    string dau = catKhoangTrang(phan[0]);
                    size_t dash = dau.find("—");
                    if (dash != string::npos)
                    {
                        kq.tieuDe = catKhoangTrang(dau.substr(0, dash));
                        string sauDash = catKhoangTrang(dau.substr(dash + 3));
                        if (!sauDash.empty()) kq.chips.push_back(sauDash);
                    }
                    else
                    {
                        kq.tieuDe = dau;
                    }
                }
                for (size_t p = 1; p < phan.size(); p++)
                {
                    string ch = catKhoangTrang(phan[p]);
                    if (!ch.empty()) kq.chips.push_back(ch);
                }
                continue;
            }

            if (s[0] == '[')
            {
                size_t closeB = s.find(']');
                if (closeB != string::npos)
                {
                    TheMon m;
                    m.stt = s.substr(1, closeB - 1);
                    string con = catKhoangTrang(s.substr(closeB + 1));
                    vector<string> p1 = tachChuoi(con, '|');
                    m.ma = p1.size() >= 1 ? catKhoangTrang(p1[0]) : "";
                    m.ten = p1.size() >= 2 ? catKhoangTrang(p1[1]) : con;

                    if (i + 1 < dongRaw.size())
                    {
                        string s2 = lamSachUTF8(dongRaw[i + 1], true);
                        vector<string> p2 = tachChuoi(s2, '|');
                        if (p2.size() >= 4)
                        {
                            m.nhom = catKhoangTrang(p2[0]);
                            m.gia = catKhoangTrang(p2[1]);
                            m.conLaiText = catKhoangTrang(p2[2]);
                            m.trangThai = catKhoangTrang(p2[3]);
                            // Trích số lượng tồn kho
                            size_t colon = m.conLaiText.find(':');
                            if (colon != string::npos)
                            {
                                string after = catKhoangTrang(m.conLaiText.substr(colon + 1));
                                m.soLuong = atoi(after.c_str());
                            }
                            i++;
                        }
                    }
                    kq.dsMon.push_back(m);
                }
            }
        }
        if (!kq.dsMon.empty())
        {
            kq.kieu = ND_THUC_DON;
            return kq;
        }
    }

    // 3. Nhật ký hoạt động (Audit log)
    if (coChua(raw, "NHẬT KÝ HOẠT ĐỘNG"))
    {
        kq.kieu = ND_NHAT_KY;
        kq.tieuDe = "NHẬT KÝ HOẠT ĐỘNG";
        for (const string &d : dongRaw)
        {
            if (laDuongKe(d)) continue;
            string s = lamSachUTF8(d, true);
            if (s.empty() || coChua(s, "NHẬT KÝ HOẠT ĐỘNG") || coChua(s, "Chưa có hoạt động")) continue;
            vector<string> p = tachChuoi(s, '|');
            if (p.size() >= 3 && p[0].size() >= 10 && p[0][4] == '-')
            {
                DongLog l;
                l.thoiGian = catKhoangTrang(p[0]);
                l.loai = catKhoangTrang(p[1]);
                string nd;
                for (size_t k = 2; k < p.size(); k++)
                    nd += (k > 2 ? " | " : "") + catKhoangTrang(p[k]);
                l.noiDung = nd;
                kq.logs.push_back(l);
            }
            else if (!kq.logs.empty())
            {
                kq.logs.back().noiDung += " • " + s;
            }
        }
        return kq;
    }

    // 4. Báo cáo / Thống kê (KPI + biểu đồ thanh ngang)
    if (coChua(raw, "BÁO CÁO TÀI CHÍNH") || coChua(raw, "THỐNG KÊ MÓN ĂN") || coChua(raw, "THỐNG KÊ KHÁCH HÀNG"))
    {
        kq.kieu = ND_THONG_KE;
        bool trongCanhBao = false;
        bool trongBieuDo = false;
        for (const string &d : dongRaw)
        {
            if (laDuongKe(d)) continue;
            string s = lamSachUTF8(d, true);
            if (s.empty()) continue;
            if (coChua(s, "BÁO CÁO TÀI CHÍNH:"))
            {
                kq.tieuDe = "BÁO CÁO TÀI CHÍNH";
                size_t col = s.find(':');
                if (col != string::npos) kq.chips.push_back(catKhoangTrang(s.substr(col + 1)));
                continue;
            }
            if (coChua(s, "THỐNG KÊ MÓN ĂN") || coChua(s, "THỐNG KÊ KHÁCH HÀNG") ||
                s == "THỐNG KÊ" || s == "XUẤT BÁO CÁO")
            {
                if (kq.tieuDe.empty()) kq.tieuDe = s;
                continue;
            }
            if (coChua(s, "Cơ cấu theo danh mục") || coChua(s, "Phân loại theo nhóm"))
            {
                trongBieuDo = true; trongCanhBao = false;
                kq.tieuDeBieuDo = s;
                continue;
            }
            if (coChua(s, "Cần nhập hàng"))
            {
                trongCanhBao = true; trongBieuDo = false;
                kq.tieuDeCanhBao = s;
                continue;
            }
            if (coChua(s, "Đã lưu báo cáo vào:"))
            {
                kq.chips.push_back(s);
                continue;
            }
            if (trongCanhBao)
            {
                if (!coChua(s, "(không có)")) kq.dsCanhBao.push_back(s);
                continue;
            }
            if (trongBieuDo)
            {
                if (coChua(s, "(không có")) continue;
                string sach = s;
                if (sach.size() >= 2 && (sach[0] == '-' || sach.rfind("•", 0) == 0))
                    sach = catKhoangTrang(sach.substr(sach[0] == '-' ? 1 : 3));
                size_t col = sach.find(':');
                if (col != string::npos)
                {
                    MucBieuDo b;
                    b.ten = catKhoangTrang(sach.substr(0, col));
                    b.giaTriHien = catKhoangTrang(sach.substr(col + 1));
                    b.giaTriSo = chuyenSoThuc(b.giaTriHien);
                    if (coChua(b.ten, "(Thu)")) b.mau = MAU_SUCCESS;
                    else if (coChua(b.ten, "(Chi)")) b.mau = MAU_DANGER;
                    else b.mau = mauNhomMon(b.ten);
                    kq.bieuDo.push_back(b);
                }
                continue;
            }
            size_t col = s.find(':');
            if (col != string::npos)
            {
                MucKPI m;
                m.nhan = catKhoangTrang(s.substr(0, col));
                m.giaTri = catKhoangTrang(s.substr(col + 1));
                if (coChua(m.nhan, "Tổng thu") || coChua(m.nhan, "Đang bán") || coChua(m.nhan, "hoạt động"))
                { m.mau = MAU_SUCCESS; m.icon = IC_XAC_NHAN; }
                else if (coChua(m.nhan, "Tổng chi") || coChua(m.nhan, "Ngừng") || coChua(m.nhan, "bị khóa"))
                { m.mau = MAU_DANGER; m.icon = IC_KHOA; }
                else if (coChua(m.nhan, "Lợi nhuận") || coChua(m.nhan, "Tạm hết"))
                { m.mau = coChua(m.giaTri, "-") ? MAU_DANGER : MAU_ACCENT; m.icon = IC_THONG_KE; }
                else if (coChua(m.nhan, "Doanh thu") || coChua(m.nhan, "kho"))
                { m.mau = MAU_INFO; m.icon = IC_TAI_CHINH; }
                else
                { m.mau = MAU_PURPLE; m.icon = IC_HOP; }
                kq.kpis.push_back(m);
            }
        }
        if (!kq.kpis.empty())
            return kq;
    }

    // 5. Danh sách nhiều hồ sơ nhân viên (nhiều "Mã NV:")
    int demMaNV = 0;
    for (const string &d : dongRaw)
        if (coChua(d, "Mã NV:")) demMaNV++;
    if (demMaNV >= 1 && (coChua(raw, "DANH SÁCH NHÂN VIÊN") || coChua(raw, "KẾT QUẢ TÌM KIẾM")))
    {
        kq.kieu = ND_HO_SO_LIST;
        TheHoSo hienTai;
        for (const string &d : dongRaw)
        {
            if (laDuongKe(d))
            {
                if (!hienTai.truong.empty()) { kq.dsHoSo.push_back(hienTai); hienTai = TheHoSo(); }
                continue;
            }
            string s = lamSachUTF8(d, true);
            if (s.empty()) continue;
            if (coChua(s, "DANH SÁCH NHÂN VIÊN") || coChua(s, "KẾT QUẢ TÌM KIẾM"))
            {
                size_t dash = s.find("—");
                if (dash != string::npos)
                {
                    kq.tieuDe = catKhoangTrang(s.substr(0, dash));
                    kq.chips.push_back(catKhoangTrang(s.substr(dash + 3)));
                }
                else kq.tieuDe = s;
                continue;
            }
            size_t col = s.find(':');
            if (col != string::npos)
            {
                CapThongTin ct{catKhoangTrang(s.substr(0, col)), catKhoangTrang(s.substr(col + 1))};
                if (ct.nhan == "Mã NV") hienTai.ma = ct.giaTri;
                hienTai.truong.push_back(ct);
            }
        }
        if (!hienTai.truong.empty()) kq.dsHoSo.push_back(hienTai);
        if (!kq.dsHoSo.empty()) return kq;
    }

    // 5B. Màn hình báo lỗi trực tiếp từ hienThiLoi() (dòng đầu tiên bắt đầu ngay bằng ❌ / ✗ / ⚠)
    {
        string dongDauTrim;
        for (const string &d : dongRaw)
        {
            if (laDuongKe(d)) continue;
            string t = catKhoangTrang(d);
            if (!t.empty()) { dongDauTrim = t; break; }
        }
        if (dongDauTrim.rfind("❌", 0) == 0 || dongDauTrim.rfind("✗", 0) == 0 || dongDauTrim.rfind("⚠", 0) == 0)
        {
            kq.kieu = ND_THONG_BAO;
            kq.mucDoTB = (dongDauTrim.rfind("⚠", 0) == 0) ? 2 : 3;
            for (const string &d : dongRaw)
            {
                if (laDuongKe(d)) continue;
                string s = lamSachUTF8(d, true);
                if (!s.empty()) kq.dongTB.push_back(s);
            }
            if (!kq.dongTB.empty())
                kq.canhBaoNhap = kq.dongTB.back();
            return kq;
        }
    }

    // 6. Thẻ chi tiết đơn hàng / checkout / giỏ hàng / món ăn / KH / NV / giao dịch / form nhập liệu
    bool trongLichSu = false;
    bool coKetQuaXacThuc = coChua(raw, "Đăng nhập thành công") || coChua(raw, "Sai tên đăng nhập");

    auto xoaCanhBaoNhapCu = [&]()
    {
        // Khi người dùng đã nhập dòng mới sau cảnh báo cũ, dọn các cảnh báo/lỗi nhập liệu cũ để không bị treo lỗi cũ
        for (size_t idx = 0; idx < kq.dsThongDiep.size();)
        {
            if (kq.dsThongDiep[idx].mucDo >= 2)
                kq.dsThongDiep.erase(kq.dsThongDiep.begin() + idx);
            else
                idx++;
        }
        kq.canhBaoNhap.clear();
    };

    auto capNhatHoacThemTruong = [&](const string &k, const string &v)
    {
        for (size_t idx = 0; idx < kq.truong.size(); idx++)
        {
            if (kq.truong[idx].nhan == k)
            {
                kq.truong[idx].giaTri = v;
                return;
            }
        }
        kq.truong.push_back({k, v});
    };

    for (size_t lineIdx = 0; lineIdx < dongRaw.size(); lineIdx++)
    {
        const string &d = dongRaw[lineIdx];
        if (laDuongKe(d)) continue;
        string s = lamSachUTF8(d, true);
        if (s.empty()) continue;

        if (coKetQuaXacThuc && s == "Đang xác thực...")
            continue;

        // Dòng tổng tiền hóa đơn / giỏ hàng
        if (coChua(s, "TỔNG TIỀN:"))
        {
            size_t col = s.find(':');
            if (col != string::npos) kq.tongTien = catKhoangTrang(s.substr(col + 1));
            continue;
        }

        // Dòng món trong hóa đơn / giỏ hàng: "1. Matcha Latte | 2 x 50.000 = 100.000 VND"
        // (Xét trước laDongTieuDeKhung để món nằm ngay trước đường kẻ ngang ──── không bao giờ bị nuốt làm tiêu đề)
        if (s.find('|') != string::npos && s.find(" x ") != string::npos && s.find(" = ") != string::npos)
        {
            string so;
            string sauSo = boSoThuTu(s, so);
            vector<string> p = tachChuoi(sauSo, '|');
            if (p.size() >= 2)
            {
                vector<string> pt = tachChuoi(p[1], '=');
                DongHoaDon hd;
                hd.stt = so.empty() ? to_string(kq.dsDongMon.size() + 1) : so;
                hd.ten = catKhoangTrang(p[0]);
                hd.chiTiet = catKhoangTrang(pt[0]);
                hd.thanhTien = pt.size() >= 2 ? catKhoangTrang(pt[1]) : "";
                kq.dsDongMon.push_back(hd);
                continue;
            }
        }

        if (coChua(s, "(Chưa có món)"))
        {
            kq.tieuDeBangMon = kq.tieuDeBangMon.empty() ? "CÁC MÓN ĐÃ CHỌN" : kq.tieuDeBangMon;
            continue;
        }

        // Dòng nằm GIỮA 2 đường kẻ khung tiêu đề (inTieuDe / khungTieuDe) -> làm tiêu đề thẻ
        bool laDongTieuDeKhung = (lineIdx > 0 && laDuongKe(dongRaw[lineIdx - 1])) &&
                                 (lineIdx + 1 < dongRaw.size() && laDuongKe(dongRaw[lineIdx + 1])) &&
                                 kq.tieuDeChiTiet.empty() && kq.truong.empty() && kq.dsDongMon.empty() &&
                                 timDauHaiChamNgoaiNgoac(s) == string::npos;
        if (laDongTieuDeKhung)
        {
            kq.tieuDeChiTiet = s;
            int mdTieuDe = 0;
            if (phanLoaiDongThongDiepDauDong(d, s, mdTieuDe) && mdTieuDe == 1)
                kq.mucDoTB = max(kq.mucDoTB, 1);
            continue;
        }

        if (coChua(s, "LỊCH SỬ ĐƠN HÀNG")) { trongLichSu = true; continue; }
        if (trongLichSu)
        {
            if (!coChua(s, "(Chưa có")) kq.lichSuDon.push_back(s);
            continue;
        }

        // Bắt TẤT CẢ các dòng cảnh báo / lỗi / thông báo thành công (⚠, ❌, ✗, ✅, ✓...) trước khi tách ':'
        int mucDoDong = 0;
        if (phanLoaiDongThongDiepDauDong(d, s, mucDoDong))
        {
            // Nếu có nhiều cảnh báo nhập liên tiếp cho cùng 1 ô, chỉ giữ cảnh báo mới nhất cho gọn gàng
            if (mucDoDong >= 2 && !kq.dsThongDiep.empty() && kq.dsThongDiep.back().mucDo >= 2)
                kq.dsThongDiep.back() = {mucDoDong, s};
            else
                kq.dsThongDiep.push_back({mucDoDong, s});
            if (mucDoDong >= 2)
                kq.canhBaoNhap = s;
            continue;
        }

        // Dòng không có dấu ':' ngoài ngoặc -> tiêu đề hoặc ghi chú hướng dẫn (KHÔNG BAO GIỜ BỎ SÓT!)
        size_t col = timDauHaiChamNgoaiNgoac(s);
        if (col == string::npos)
        {
            if (coChua(s, "GIỎ HÀNG") || coChua(s, "CÁC MÓN ĐÃ CHỌN"))
                kq.tieuDeBangMon = s;
            else if (kq.tieuDeChiTiet.empty() && kq.truong.empty() && kq.dsThongDiep.empty())
                kq.tieuDeChiTiet = s;
            else
                kq.dsThongDiep.push_back({0, s});
            continue;
        }

        // Cặp Key : Value (hỗ trợ cả lời nhắc dài có ngoặc như "Mã nhân viên (VD: NV002): NV001")
        string kGoc = catKhoangTrang(s.substr(0, col));
        string v = catKhoangTrang(s.substr(col + 1));
        if (kGoc.empty()) continue;

        // Các câu dẫn kết thúc bằng dấu ':' (ví dụ "Đây là lần chạy đầu tiên. Đã tạo tài khoản quản lý mặc định:")
        bool coKhoangTrangSauHaiCham = (!d.empty() && d.back() == ' ');
        if (v.empty() && !coKhoangTrangSauHaiCham &&
            (kGoc.size() > 36 || coChua(kGoc, "Đã tạo") || coChua(kGoc, "đã thay đổi")))
        {
            if (kq.tieuDeChiTiet.empty() && kq.truong.empty())
                kq.tieuDeChiTiet = kGoc;
            else
                kq.dsThongDiep.push_back({0, kGoc});
            continue;
        }

        if (kGoc.size() > 96)
        {
            kq.dsThongDiep.push_back({0, s});
            continue;
        }

        // Có trường nhập liệu mới xuất hiện sau cảnh báo cũ -> dọn cảnh báo cũ
        xoaCanhBaoNhapCu();

        string k = rutGonNhanTruong(kGoc);
        if (k.rfind("✓ ", 0) == 0) k = catKhoangTrang(k.substr(4));

        if (v.empty() && coKhoangTrangSauHaiCham)
            v = "(chưa nhập)";

        if (k == "Mã đơn")
        {
            size_t mo = v.find('['), dong = v.find(']');
            if (mo != string::npos && dong != string::npos && dong > mo)
            {
                kq.nhanChinh = catKhoangTrang(v.substr(mo + 1, dong - mo - 1));
                v = catKhoangTrang(v.substr(0, mo));
            }
        }
        capNhatHoacThemTruong(k, v);
    }

    // Tính mức độ thông báo cao nhất đang có trong màn hình chi tiết / form
    for (const auto &td : kq.dsThongDiep)
        kq.mucDoTB = max(kq.mucDoTB, td.mucDo);

    if (!kq.truong.empty() || !kq.dsDongMon.empty() || !kq.tongTien.empty())
    {
        if (kq.tieuDeChiTiet.empty() && kq.truong.empty())
            kq.tieuDeChiTiet = kq.tieuDeBangMon.empty() ? "DANH SÁCH MÓN" : kq.tieuDeBangMon;
        kq.kieu = ND_CHI_TIET;
        return kq;
    }

    // 7. Hộp thông báo (thành công / cảnh báo / lỗi / thông tin)
    kq.dongTB.clear();
    kq.mucDoTB = 0;
    if (dongRaw.size() <= 16)
    {
        kq.kieu = ND_THONG_BAO;
        if (coChua(raw, "❌") || coChua(raw, "✗") || coChua(raw, "✘") || coChua(raw, "Lỗi") || coChua(raw, "LỖI") ||
            coChua(raw, "Sai tên đăng nhập") || coChua(raw, "đã tồn tại") || coChua(raw, "Mật khẩu phải có") ||
            coChua(raw, "Không tìm thấy") || coChua(raw, "Không thể") || coChua(raw, "không đủ") ||
            coChua(raw, "không còn bán") || coChua(raw, "không khớp") || coChua(raw, "không đúng"))
            kq.mucDoTB = 3;
        else if (coChua(raw, "⚠") || coChua(raw, "Không được để trống") || coChua(raw, "Không được chứa") ||
                 coChua(raw, "vui lòng nhập lại") || coChua(raw, "Chưa có") || coChua(raw, "chưa có") ||
                 coChua(raw, "Không có") || coChua(raw, "trống") || coChua(raw, "không còn món"))
            kq.mucDoTB = 2;
        else if (coChua(raw, "✅") || coChua(raw, "✓") || coChua(raw, "thành công") || coChua(raw, "Thành công") ||
                 coChua(raw, "Đã lưu") || coChua(raw, "Đã xác nhận") || coChua(raw, "Đã từ chối") ||
                 coChua(raw, "Đã hủy đơn") || coChua(raw, "Đã tạo") || coChua(raw, "Đã xóa") ||
                 coChua(raw, "Đã cập nhật") || coChua(raw, "Đã đổi") || coChua(raw, "Đã khóa") ||
                 coChua(raw, "Đã mở khóa") || coChua(raw, "Đã bật") || coChua(raw, "Đã tắt"))
            kq.mucDoTB = 1;
        else
            kq.mucDoTB = 0;

        for (const string &d : dongRaw)
        {
            if (laDuongKe(d)) continue;
            string s = lamSachUTF8(d, true);
            if (!s.empty()) kq.dongTB.push_back(s);
        }
        if (kq.mucDoTB >= 2 && !kq.dongTB.empty())
            kq.canhBaoNhap = kq.dongTB.back();
        return kq;
    }

    // 8. Fallback: văn bản được tô màu gọn gàng trong thẻ kính
    kq.kieu = ND_VAN_BAN;
    for (const string &d : dongRaw)
    {
        if (laDuongKe(d))
        {
            kq.dongVB.push_back({sf::String(), MAU_BORDER, true});
            continue;
        }
        DongVanBan dv;
        dv.chu = chuHienThi(d, g->fontChu, false);
        if (coChua(d, "❌") || coChua(d, "Lỗi") || coChua(d, "LỖI")) dv.mau = MAU_DANGER;
        else if (coChua(d, "⚠")) dv.mau = MAU_WARNING;
        else if (coChua(d, "✅") || coChua(d, "thành công")) dv.mau = MAU_SUCCESS;
        else if (coChua(d, "🔔")) dv.mau = MAU_ACCENT;
        else dv.mau = MAU_TEXT;
        kq.dongVB.push_back(dv);
    }
    return kq;
}

void dungLaiNoiDung()
{
    if (g->phienBanDaDung == g->boDem.phienBan)
        return;
    g->phienBanDaDung = g->boDem.phienBan;
    g->parsed = phanTichNoiDung(g->boDem.noiDung);
    g->cuon = g->cuonDich = 0;
    g->caoNoiDung = 0;
}

// ============================================================
// 8. KHỞI TẠO & HIỆU ỨNG NỀN SANG TRỌNG
// ============================================================
void khoiTao()
{
    if (g)
        return;
    g = new TrangThai();
    g->cacheDoRong.reserve(512);
    srand((unsigned)time(nullptr));

    auto duTiengViet = [](const sf::Font &f) {
        return f.hasGlyph(0x1EDF) && f.hasGlyph(0x1EBF) && f.hasGlyph(0x0110);
    };

    // Thử bằng biến cục bộ để giải phóng ngay các font ứng viên không đạt chuẩn tiếng Việt, chỉ mở 1 lần vào font đích
    auto napFontTotNhat = [&](sf::Font &dich, const char *const ds[], size_t soLuong, bool choPhepThieuDau) -> bool
    {
        string duPhong;
        for (size_t i = 0; i < soLuong; i++)
        {
            sf::Font thu;
            if (moFont(thu, ds[i]))
            {
                if (duTiengViet(thu))
                    return moFont(dich, ds[i]);
                if (choPhepThieuDau && duPhong.empty())
                    duPhong = ds[i];
            }
        }
        return !duPhong.empty() && moFont(dich, duPhong);
    };

    const char *dsFontChu[] = {
        "assets/font_noidung.ttf",
        "C:/Windows/Fonts/consola.ttf",
        "C:/Windows/Fonts/cour.ttf",
        "/System/Library/Fonts/Supplemental/Courier New.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
        "/usr/share/fonts/TTF/DejaVuSansMono.ttf",
        "/System/Library/Fonts/SFNSMono.ttf",
        "/System/Library/Fonts/Menlo.ttc"
    };
    if (!napFontTotNhat(g->fontChu, dsFontChu, sizeof(dsFontChu) / sizeof(dsFontChu[0]), true))
        throw LoiHeThong("Không tìm thấy font chữ. Hãy chép 1 file .ttf vào assets/font_noidung.ttf");

    const char *dsFontChuDam[] = {
        "assets/font_noidung_bold.ttf",
        "C:/Windows/Fonts/consolab.ttf",
        "C:/Windows/Fonts/courbd.ttf",
        "/System/Library/Fonts/Supplemental/Courier New Bold.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf",
        "/usr/share/fonts/TTF/DejaVuSansMono-Bold.ttf"
    };
    g->coFontChuDam = napFontTotNhat(g->fontChuDam, dsFontChuDam, sizeof(dsFontChuDam) / sizeof(dsFontChuDam[0]), false);

    const char *dsFontNut[] = {
        "assets/font_nut.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/System/Library/Fonts/SFNS.ttf",
        "/Library/Fonts/Arial Unicode.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf"
    };
    g->coFontNut = napFontTotNhat(g->fontNut, dsFontNut, sizeof(dsFontNut) / sizeof(dsFontNut[0]), false);

    // Nạp mặt chữ Bold gốc (native Bold) để chữ in đậm ở kích thước nhỏ luôn sắc nét, không bị nhòe nét
    const char *dsFontNutDam[] = {
        "assets/font_nut_bold.ttf",
        "C:/Windows/Fonts/segoeuib.ttf",
        "C:/Windows/Fonts/arialbd.ttf",
        "/System/Library/Fonts/Supplemental/Arial Bold.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/TTF/DejaVuSans-Bold.ttf"
    };
    g->coFontNutDam = napFontTotNhat(g->fontNutDam, dsFontNutDam, sizeof(dsFontNutDam) / sizeof(dsFontNutDam[0]), false);

    unsigned winW = RONG, winH = CAO;
#ifdef _WIN32
    // Bật Per-Monitor HiDPI trên Windows để tránh Windows DWM phóng to ảnh bitmap gây mờ toàn bộ chữ
    if (HMODULE u32 = GetModuleHandleA("user32.dll"))
    {
        typedef BOOL(WINAPI * SetDpiCtxFn)(HANDLE);
        typedef BOOL(WINAPI * SetDpiAwareFn)(void);
        SetDpiCtxFn fnCtx = (SetDpiCtxFn)(void *)GetProcAddress(u32, "SetProcessDpiAwarenessContext");
        if (!fnCtx || !fnCtx((HANDLE)(intptr_t)-4)) // DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2
        {
            SetDpiAwareFn fnAware = (SetDpiAwareFn)(void *)GetProcAddress(u32, "SetProcessDPIAware");
            if (fnAware) fnAware();
        }
    }
    if (HDC hdc = GetDC(nullptr))
    {
        int dpiX = GetDeviceCaps(hdc, LOGPIXELSX);
        ReleaseDC(nullptr, hdc);
        if (dpiX > 96)
        {
            float scale = (float)dpiX / 96.0f;
            sf::VideoMode desk = sf::VideoMode::getDesktopMode();
            unsigned dw = desk.size.x, dh = desk.size.y;
            if (dw > 0 && dh > 0)
                scale = min(scale, min((dw * 0.92f) / (float)RONG, (dh * 0.88f) / (float)CAO));
            if (scale > 1.02f)
            {
                winW = (unsigned)std::lround(RONG * scale);
                winH = (unsigned)std::lround(CAO * scale);
            }
        }
    }
#endif

    string tieuDe = "Bistro Manager — Hệ thống quản lý nhà hàng";
    sf::ContextSettings caiDat;
    caiDat.depthBits = 0;
    caiDat.stencilBits = 0;
#ifdef __APPLE__
    // Trên màn Retina 2x (2400x1520), 2x MSAA giữ biên mượt tương đương 8x nhưng giảm ~75% RAM bộ đệm khung hình
    caiDat.antiAliasingLevel = 2;
#else
    caiDat.antiAliasingLevel = (winW > RONG) ? 2 : 4;
#endif
    g->cuaSo = new sf::RenderWindow(sf::VideoMode({winW, winH}), sfU8(tieuDe),
                                    sf::Style::Titlebar | sf::Style::Close, sf::State::Windowed, caiDat);
    g->troTay = sf::Cursor::createFromSystem(sf::Cursor::Type::Hand);
    g->troMuiTen = sf::Cursor::createFromSystem(sf::Cursor::Type::Arrow);
    g->troChu = sf::Cursor::createFromSystem(sf::Cursor::Type::Text);

    // Dùng VSync phần cứng (hỗ trợ mượt 60Hz lẫn 120Hz ProMotion / màn hình tần số quét cao,
    // không dùng kèm setFramerateLimit để tránh xung đột sleep gây khựng khung hình khi cuộn)
    g->cuaSo->setVerticalSyncEnabled(true);
    g->cuaSo->setKeyRepeatEnabled(true);

#ifdef __APPLE__
    void *nsw = (void *)g->cuaSo->getNativeHandle();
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
            // Bật bề mặt OpenGL Retina (2x native pixel) trên macOS để chữ và đường nét siêu sắc nét
            if (Ivar ivDpi = class_getInstanceVariable(object_getClass(contentView), "m_highDpi"))
            {
                *((bool *)((char *)contentView + ivar_getOffset(ivDpi))) = true;
                ((void (*)(id, SEL, signed char))objc_msgSend)(
                    contentView, sel_registerName("setWantsBestResolutionOpenGLSurface:"), (signed char)1);
                ((void (*)(id, SEL))objc_msgSend)(contentView, sel_registerName("updateScaleFactor"));
                id glCtx = ((id(*)(id, SEL))objc_msgSend)(contentView, sel_registerName("openGLContext"));
                if (glCtx)
                    ((void (*)(id, SEL))objc_msgSend)(glCtx, sel_registerName("update"));
            }
        }
    }
#endif

    // Xử lý sự kiện Resize khởi tạo (nếu có) và đồng bộ View logic 1200x760 trên framebuffer HiDPI
    dongBoViewDPI(*g->cuaSo);
    while (std::optional<sf::Event> ev = g->cuaSo->pollEvent())
    {
        if (ev->is<sf::Event::Resized>())
            dongBoViewDPI(*g->cuaSo);
    }
    dongBoViewDPI(*g->cuaSo);

    g->caoDongVB = (float)std::ceil(g->fontChu.getLineSpacing((unsigned)std::lround(CO_CHU_NOI_DUNG * g->heSoDPI)) / g->heSoDPI) + 4.0f;

    // 4 quầng sáng ambient chuyển động êm ái (phong cách web SaaS hiện đại)
    g->quang.push_back({180, 180, 260, 0.0f, sf::Color(245, 166, 35, 18)});
    g->quang.push_back({1020, 200, 290, 1.8f, sf::Color(96, 165, 250, 16)});
    g->quang.push_back({940, 620, 250, 3.2f, sf::Color(244, 114, 182, 14)});
    g->quang.push_back({240, 640, 270, 4.7f, sf::Color(52, 211, 153, 12)});

    g->coutCu = cout.rdbuf(&g->boDem);
}

void batDauManHinh(const string &tieuDe)
{
    g->tieuDeMan = tieuDe;
    g->tMo = 0;
    g->tHoatDongCuoi = g->dongHo.getElapsedTime().asSeconds();
    g->dongHoKhung.restart();
}

void capNhatThoiGian()
{
    g->dt = min(g->dongHoKhung.restart().asSeconds(), 0.05f);
    g->t = g->dongHo.getElapsedTime().asSeconds();
    g->tMo += g->dt;
    g->lac = max(0.0f, g->lac - g->dt);
}

// Khi màn hình hoàn toàn đứng yên (không thao tác chuột/phím, không cuộn, không còn hạt nổ/chuyển cảnh),
// hạ nhịp chờ nhẹ nhàng để giảm tải bộ đệm GPU/CPU; bung lại tức thì VSync 60/120Hz ngay khi có tương tác.
void nghiNeuNhanRoi(bool dangCuonMenu = false)
{
    if (!g) return;
    bool dangCuonND = fabs(g->cuon - g->cuonDich) > (0.3f / g->heSoDPI);
    if (!dangCuonMenu && !dangCuonND && !g->dangKeoThanhCuon &&
        (g->t - g->tHoatDongCuoi) > 0.35f && g->tMo > 0.65f && g->lac <= 0.001f &&
        g->hat.empty() && g->vong.empty())
    {
        sf::sleep(sf::milliseconds(36));
    }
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
        h.tuoiTho = h.song = ngauNhien(0.32f, 0.65f);
        h.r = ngauNhien(1.8f, 3.8f);
        h.mau = tronMau(mau, sf::Color::White, ngauNhien(0.0f, 0.55f));
        g->hat.push_back(h);
    }
    g->vong.push_back({x, y, 0, mau});
}

void xuLySuKienChung(const SuKien &sk)
{
    if (sk.loai == SK_DONG)
        throw LoiNhap("Người dùng đã đóng cửa sổ");
    g->tHoatDongCuoi = g->dongHo.getElapsedTime().asSeconds();
    if (sk.loai == SK_CHUOT_DI || sk.loai == SK_CHUOT_XUONG || sk.loai == SK_CHUOT_LEN)
    {
        g->chuotX = sk.x;
        g->chuotY = sk.y;
    }
}

void veNen()
{
    // Gradient nền tối sâu sang trọng
    veGradient(0, 0, (float)RONG, (float)CAO,
               sf::Color(11, 14, 23), sf::Color(18, 22, 36),
               sf::Color(14, 18, 30), sf::Color(26, 20, 34));

    // Các quầng sáng ambient chuyển động cực dịu
    for (size_t i = 0; i < g->quang.size(); i++)
    {
        QuangNen &q = g->quang[i];
        float ox = q.x + sin(g->t * 0.28f + q.pha) * 55.0f;
        float oy = q.y + cos(g->t * 0.22f + q.pha) * 35.0f;
        for (int k = 0; k < 5; k++)
            veTron(ox, oy, q.r - k * (q.r * 0.16f), doTrong(q.mau, 0.55f + k * 0.12f));
    }

    // Lưới chấm mờ tinh tế (tạo chiều sâu như giao diện web SaaS)
    if (g->luoiCham.getVertexCount() == 0)
    {
        g->luoiCham.setPrimitiveType(sf::PrimitiveType::Points);
        for (float y = 24; y < CAO; y += 36)
            for (float x = 24; x < RONG; x += 36)
                g->luoiCham.append(taoDinh(x, y, sf::Color(255, 255, 255, 11)));
    }
    g->cuaSo->draw(g->luoiCham);

    // Ánh sáng theo con trỏ chuột (nhẹ, sang)
    for (int i = 0; i < 4; i++)
        veTron(g->chuotX, g->chuotY, 130.0f - i * 26.0f, sf::Color(245, 166, 35, 5));
}

void veThanhTren(const string &rolePill = "")
{
    // Thanh điều hướng kính mờ kiểu web
    veHopBo(0, 0, (float)RONG, CAO_NAV, 0, sf::Color(12, 16, 26, 232));
    veGradient(0, CAO_NAV - 2, (float)RONG, 2,
               sf::Color(245, 166, 35, 190), sf::Color(255, 107, 107, 120),
               sf::Color(96, 165, 250, 90), sf::Color(245, 166, 35, 190));

    // Badge logo vàng hổ phách
    veHopBo(26, 11, 40, 40, 12, sf::Color(245, 166, 35, 32), sf::Color(245, 166, 35, 130), 1.2f);
    veLogoCloche(46, 32, 22, MAU_ACCENT);

    veChu(g->fontNut, sfU8("BISTRO MANAGER"), 18, 78, 12, MAU_TEXT, true);
    veChu(g->fontNut, sfU8("Hệ thống quản lý nhà hàng chuyên nghiệp"), 11, 78, 36, MAU_MUTED);

    // Đồng hồ & pill vai trò góc phải
    string gio = ngayGioHienTai();
    vePill(RONG - 165, 18, gio, MAU_TEXT, sf::Color(255, 255, 255, 14), 13, false, 1.0f, 13, 26);
    if (!rolePill.empty())
    {
        sf::Color mc = mauTrangThai(rolePill);
        float wp = doRong(g->fontNut, sfU8(rolePill), 12, true) + 24;
        vePill(RONG - 165 - wp - 10, 18, rolePill, mc, doTrong(mc, 0.16f), 12, true, 1.0f, 12, 26);
    }

    // Dải tiêu đề màn hình bên dưới navbar
    if (!g->tieuDeMan.empty())
    {
        float a = easeOut(g->tMo / 0.35f);
        sf::String s = catChoVua(g->fontNut, chuHienThi(g->tieuDeMan, g->fontNut, true), 23, RONG - 400.0f, true);
        float rw = veChu(g->fontNut, s, 23, 30 + (1 - a) * -14, 78, doTrong(MAU_TEXT, a), true);
        veGradient(30, 111, min(rw, 260.0f) * easeOut(g->tMo / 0.55f), 3,
                   MAU_ACCENT, MAU_ACCENT_2, MAU_ACCENT, MAU_ACCENT_2);
    }
}

void veHieuUng()
{
    for (size_t i = 0; i < g->vong.size();)
    {
        VongSong &v = g->vong[i];
        v.t += g->dt;
        float p = v.t / 0.45f;
        if (p >= 1) { g->vong.erase(g->vong.begin() + i); continue; }
        veTron(v.x, v.y, 10 + 75 * easeOut(p), sf::Color::Transparent, doTrong(v.mau, 1 - p), 2.5f * (1 - p) + 0.8f);
        i++;
    }
    for (size_t i = 0; i < g->hat.size();)
    {
        HatNo &h = g->hat[i];
        h.song -= g->dt;
        if (h.song <= 0) { g->hat.erase(g->hat.begin() + i); continue; }
        h.vx *= (1 - 2.6f * g->dt);
        h.vy = h.vy * (1 - 2.6f * g->dt) + 240 * g->dt;
        h.x += h.vx * g->dt;
        h.y += h.vy * g->dt;
        float p = h.song / h.tuoiTho;
        veTron(h.x, h.y, h.r * p, doTrong(h.mau, p));
        i++;
    }
}

void cuonNoiDung(float delta, bool laBanhXeRoiRac = false)
{
    if (!g) return;
    // Phân biệt trackpad đa điểm (delta nhỏ liên tục, đã có quán tính gốc của HĐH -> bám tay nhanh)
    // và con lăn chuột từng khấc (|delta| >= 0.95 -> bước cuộn hợp lý + nội suy mượt êm).
    if (laBanhXeRoiRac)
    {
        bool laTrackpad = fabs(delta) < 0.95f;
        float buoc = laTrackpad ? (delta * 64.0f) : (delta * 84.0f);
        g->doMemCuon = laTrackpad ? 30.0f : 20.0f;
        g->cuonDich -= buoc;
    }
    else
    {
        g->doMemCuon = 20.0f;
        g->cuonDich -= delta;
    }
    if (g->caoNoiDung > 0 && g->caoKhungCuon > 0)
    {
        float scrollMax = max(0.0f, g->caoNoiDung - g->caoKhungCuon + 10.0f);
        g->cuonDich = kep(g->cuonDich, 0.0f, scrollMax);
    }
    else if (g->cuonDich < 0.0f)
    {
        g->cuonDich = 0.0f;
    }
}

// Kéo hoặc bấm trực tiếp trên thanh cuộn bên phải khung nội dung
bool xuLySuKienThanhCuon(const SuKien &sk)
{
    if (!g || g->caoKhungCuon <= 0 || g->caoNoiDung <= g->caoKhungCuon + 4.0f)
    {
        if (sk.loai == SK_CHUOT_LEN && g) g->dangKeoThanhCuon = false;
        return false;
    }

    float x = g->xKhungCuon, y = g->yKhungCuon, w = g->wKhungCuon, h = g->caoKhungCuon;
    float trackY = y + 8.0f;
    float trackH = max(20.0f, h - 16.0f);
    float thumbH = max(36.0f, trackH * (h / g->caoNoiDung));
    float scrollMax = max(1.0f, g->caoNoiDung - h + 10.0f);
    float ratio = kep(g->cuon / scrollMax, 0.0f, 1.0f);
    float thumbY = trackY + (trackH - thumbH) * ratio;

    if (sk.loai == SK_CHUOT_XUONG && sk.chuotTrai)
    {
        if (sk.x >= x + w - 16.0f && sk.x <= x + w + 6.0f && sk.y >= y && sk.y <= y + h)
        {
            g->dangKeoThanhCuon = true;
            if (sk.y >= thumbY && sk.y <= thumbY + thumbH)
            {
                g->lechKeoThanhCuon = sk.y - thumbY;
            }
            else
            {
                g->lechKeoThanhCuon = thumbH * 0.5f;
                float rMoi = kep((sk.y - trackY - g->lechKeoThanhCuon) / max(1.0f, trackH - thumbH), 0.0f, 1.0f);
                g->cuon = g->cuonDich = rMoi * scrollMax;
            }
            return true;
        }
    }
    else if (sk.loai == SK_CHUOT_DI && g->dangKeoThanhCuon)
    {
        float rMoi = kep((sk.y - trackY - g->lechKeoThanhCuon) / max(1.0f, trackH - thumbH), 0.0f, 1.0f);
        g->cuon = g->cuonDich = rMoi * scrollMax;
        return true;
    }
    else if (sk.loai == SK_CHUOT_LEN && g->dangKeoThanhCuon)
    {
        g->dangKeoThanhCuon = false;
        return true;
    }
    return false;
}

// ============================================================
// 9. VẼ CÁC LOẠI THẺ WEB ĐẸP TRONG KHUNG NỘI DUNG (CÓ CULLING NGOÀI KHUNG NHÌN)
// ============================================================

// 9.1. Lưới thẻ thực đơn (Dish Card Grid) — đẹp như web đặt món thật
float veLuoiThucDon(float x, float y, float w, float yTop, float yBottom, float scrollY, float a, const vector<string> &chips)
{
    float yy = y - scrollY;

    // Thanh header lọc nhỏ gọn
    if (yy + 34.0f >= yTop - 16.0f && yy <= yBottom + 16.0f)
    {
        float cx = x;
        if (!g->parsed.tieuDe.empty())
        {
            float wt = veChu(g->fontNut, sfU8(g->parsed.tieuDe), 15, cx, yy + 4, MAU_MUTED, true);
            cx += wt + 14;
        }
        for (const string &ch : chips)
        {
            sf::Color mc = coChua(ch, "Nhóm") ? MAU_ACCENT : (coChua(ch, "Trang") ? MAU_INFO : MAU_SUCCESS);
            cx += vePill(cx, yy, ch, mc, doTrong(mc, 0.14f), 12, true, a, 12, 26) + 8;
        }
    }
    yy += 40;

    int cols = (w >= 900) ? 3 : 2;
    float gap = 16.0f;
    float cardW = (w - gap * (cols - 1)) / cols;
    float cardH = 168.0f;

    const auto &ds = g->parsed.dsMon;
    for (size_t i = 0; i < ds.size(); i++)
    {
        int col = (int)i % cols;
        int row = (int)i / cols;
        float cardX = x + col * (cardW + gap);
        float cardY = yy + row * (cardH + gap);

        // Culling: bỏ qua hoàn toàn các thẻ nằm ngoài vùng hiển thị để cuộn mượt tuyệt đối
        if (cardY + cardH < yTop - 20.0f || cardY > yBottom + 20.0f)
            continue;

        const TheMon &m = ds[i];
        sf::Color mauCat = mauNhomMon(m.nhom);
        bool hover = g->chuotX >= cardX && g->chuotX <= cardX + cardW &&
                     g->chuotY >= cardY && g->chuotY <= cardY + cardH &&
                     g->chuotY >= Y_NOI_DUNG && g->chuotY <= yBottom;
        float lift = hover ? -3.0f : 0.0f;
        float cY = cardY + lift;

        // Nền card kính mờ + vạch màu danh mục phía trên
        veTheKinh(cardX, cY, cardW, cardH, 16,
                  hover ? MAU_CARD_ALT : MAU_CARD,
                  hover ? doTrong(mauCat, 0.65f) : MAU_BORDER,
                  a, true, mauCat);

        // Vùng minh họa vector bên trái
        float iconCX = cardX + 42;
        float iconCY = cY + 46;
        veTron(iconCX, iconCY, 26, doTrong(mauCat, 0.15f * a), doTrong(mauCat, 0.45f * a), 1.3f);
        veIcon(iconNhomMon(m.nhom), iconCX, iconCY, 16, mauCat, a);

        // Huy hiệu số thứ tự (#1) + Mã món (A001) + Nhóm món
        float topX = cardX + 80;
        topX += vePill(topX, cY + 18, "#" + m.stt, MAU_TEXT, sf::Color(255, 255, 255, 22), 11, true, a, 8, 20) + 6;
        topX += vePill(topX, cY + 18, m.ma, MAU_INFO, doTrong(MAU_INFO, 0.14f), 11, true, a, 8, 20);

        veChu(g->fontNut, sfU8(m.nhom), 12, cardX + 80, cY + 44, doTrong(mauCat, 0.95f * a), true);

        // Tên món nổi bật (tối đa 2 dòng)
        vector<sf::String> tenDong = ngatDongChoVua(g->fontNut, chuHienThi(m.ten, g->fontNut, true), 18, cardW - 36, 2, true);
        float ty = cY + 76;
        for (const sf::String &td : tenDong)
        {
            veChu(g->fontNut, td, 18, cardX + 18, ty, doTrong(MAU_TEXT, a), true);
            ty += 22;
        }

        // Đường kẻ mỏng ngăn chân thẻ
        veHopBo(cardX + 18, cY + cardH - 46, cardW - 36, 1, 0, sf::Color(255, 255, 255, (uint8_t)(18 * a)));

        // Giá tiền màu vàng hổ phách lớn nổi bật
        veChu(g->fontNut, sfU8(m.gia), 18, cardX + 18, cY + cardH - 36, doTrong(MAU_ACCENT, a), true);

        // Trạng thái tồn kho góc phải
        sf::Color mcStock = MAU_SUCCESS;
        string nhanStock = m.conLaiText;
        if (coChua(m.trangThai, "Ngừng")) { mcStock = MAU_MUTED; nhanStock = "Ngừng KD"; }
        else if (coChua(m.trangThai, "Tạm hết") || m.soLuong == 0) { mcStock = MAU_DANGER; nhanStock = "Hết hàng"; }
        else if (m.soLuong <= 5) { mcStock = MAU_WARNING; }

        sf::String ss = chuHienThi(nhanStock, g->fontNut, true);
        float ws = doRong(g->fontNut, ss, 11, true) + 18;
        vePill(cardX + cardW - ws - 14, cY + cardH - 36, nhanStock, mcStock, doTrong(mcStock, 0.16f), 11, true, a, 9, 22);
    }

    int rows = ((int)ds.size() + cols - 1) / cols;
    return 40 + rows * (cardH + gap);
}

// 9.2. Vẽ bảng hóa đơn / giỏ hàng dạng Receipt Card
float veBangHoaDon(float x, float y, float w, const string &tieuDe,
                   const vector<DongHoaDon> &ds, const string &tongTien, float a, float minH = 0,
                   float yTop = -1e6f, float yBottom = 1e6f)
{
    float headH = 44.0f;
    float rowH = 38.0f;
    float colHeaderH = 28.0f;
    float bodyH = ds.empty() ? 58.0f : (colHeaderH + ds.size() * rowH);
    float footH = tongTien.empty() ? 16.0f : 58.0f;
    float h = max(minH, headH + bodyH + footH);

    if (y + h < yTop - 20.0f || y > yBottom + 20.0f)
        return h;

    veTheKinh(x, y, w, h, 16, MAU_CARD, MAU_BORDER, a, true, MAU_ACCENT);

    // Header
    veIcon(IC_GIO_HANG, x + 28, y + 24, 11, MAU_ACCENT, a);
    veChu(g->fontNut, sfU8(tieuDe.empty() ? "CHI TIẾT MÓN" : tieuDe), 15, x + 48, y + 14, doTrong(MAU_TEXT, a), true);
    veHopBo(x + 16, y + headH, w - 32, 1, 0, sf::Color(255, 255, 255, (uint8_t)(20 * a)));

    float cy = y + headH + 6;
    if (ds.empty())
    {
        sf::String tr = sfU8("Chưa có món nào được chọn");
        float wt = doRong(g->fontNut, tr, 14);
        veChu(g->fontNut, tr, 14, x + (w - wt) / 2, cy + 16, doTrong(MAU_MUTED, a));
    }
    else
    {
        // Header cột
        veChu(g->fontNut, sfU8("MÓN"), 12, x + 20, cy + 4, doTrong(MAU_MUTED, a), true);
        veChu(g->fontNut, sfU8("SL × ĐƠN GIÁ"), 12, x + w * 0.56f, cy + 4, doTrong(MAU_MUTED, a), true);
        sf::String hTT = sfU8("THÀNH TIỀN");
        veChu(g->fontNut, hTT, 12, x + w - 20 - doRong(g->fontNut, hTT, 12, true), cy + 4, doTrong(MAU_MUTED, a), true);
        cy += colHeaderH;

        for (size_t i = 0; i < ds.size(); i++)
        {
            if (cy + rowH >= yTop - 16.0f && cy <= yBottom + 16.0f)
            {
                if (i % 2 == 0)
                    veHopBo(x + 12, cy, w - 24, rowH - 2, 8, sf::Color(255, 255, 255, (uint8_t)(9 * a)));
                const DongHoaDon &hd = ds[i];
                vePill(x + 18, cy + 8, hd.stt, MAU_ACCENT, doTrong(MAU_ACCENT, 0.14f), 11, true, a, 7, 20);
                sf::String ten = catChoVua(g->fontNut, chuHienThi(hd.ten, g->fontNut, true), 14, max(60.0f, w * 0.56f - 62.0f), true);
                veChu(g->fontNut, ten, 14, x + 50, cy + 9, doTrong(MAU_TEXT, a), true);
                veChu(g->fontChu, sfU8(hd.chiTiet), 13, x + w * 0.56f, cy + 10, doTrong(MAU_MUTED, a));
                sf::String tt = sfU8(hd.thanhTien);
                veChu(g->fontNut, tt, 14, x + w - 20 - doRong(g->fontNut, tt, 14, true), cy + 9, doTrong(MAU_TEXT, a), true);
            }
            cy += rowH;
        }
    }

    if (!tongTien.empty())
    {
        float fy = y + h - footH;
        veHopBo(x + 16, fy + 4, w - 32, footH - 16, 12,
                doTrong(MAU_ACCENT, 0.14f * a), doTrong(MAU_ACCENT, 0.45f * a), 1.2f);
        veChu(g->fontNut, sfU8("TỔNG THANH TOÁN"), 13, x + 30, fy + 18, doTrong(MAU_TEXT, a), true);
        sf::String st = sfU8(tongTien);
        veChu(g->fontNut, st, 20, x + w - 30 - doRong(g->fontNut, st, 20, true), fy + 13, doTrong(MAU_ACCENT, a), true);
    }
    return h;
}

// 9.3. Vẽ thẻ Key-Value (đơn hàng, thông tin giao hàng, khách hàng, nhân viên, món ăn, giao dịch)
float veTheTruong(float x, float y, float w, const string &tieuDe, const string &nhanPhu,
                  const vector<CapThongTin> &truong, LoaiIcon icon, sf::Color accent, float a, float minH = 0,
                  float yTop = -1e6f, float yBottom = 1e6f)
{
    float headH = 48.0f;
    float rowH = 34.0f;
    float h = max(minH, headH + truong.size() * rowH + 18.0f);

    if (y + h < yTop - 20.0f || y > yBottom + 20.0f)
        return h;

    veTheKinh(x, y, w, h, 16, MAU_CARD, MAU_BORDER, a, true, accent);

    veTron(x + 28, y + 25, 13, doTrong(accent, 0.18f * a));
    veIcon(icon, x + 28, y + 25, 9, accent, a);
    veChu(g->fontNut, sfU8(tieuDe.empty() ? "THÔNG TIN CHI TIẾT" : tieuDe), 15, x + 50, y + 15, doTrong(MAU_TEXT, a), true);

    if (!nhanPhu.empty())
    {
        sf::Color mc = mauTrangThai(nhanPhu);
        sf::String sp = sfU8(nhanPhu);
        float wp = doRong(g->fontNut, sp, 11, true) + 20;
        vePill(x + w - wp - 16, y + 14, nhanPhu, mc, doTrong(mc, 0.18f), 11, true, a, 10, 22);
    }
    veHopBo(x + 16, y + headH, w - 32, 1, 0, sf::Color(255, 255, 255, (uint8_t)(20 * a)));

    float cy = y + headH + 10;
    float maxNhanW = 140.0f;
    for (size_t i = 0; i < truong.size(); i++)
        maxNhanW = max(maxNhanW, doRong(g->fontNut, sfU8(truong[i].nhan), 13, coChua(truong[i].nhan, "Lý do")) + 20.0f);
    float labelW = min(maxNhanW, min(260.0f, w * 0.44f));
    for (size_t i = 0; i < truong.size(); i++)
    {
        if (cy + rowH >= yTop - 16.0f && cy <= yBottom + 16.0f)
        {
            const CapThongTin &ct = truong[i];
            bool laLyDo = coChua(ct.nhan, "Lý do");
            if (laLyDo)
                veHopBo(x + 14, cy - 2, w - 28, rowH - 2, 8, doTrong(MAU_DANGER, 0.14f * a), doTrong(MAU_DANGER, 0.4f * a), 1.0f);
            else if (i % 2 == 0)
                veHopBo(x + 14, cy - 2, w - 28, rowH - 2, 8, sf::Color(255, 255, 255, (uint8_t)(7 * a)));

            sf::String sNhan = catChoVua(g->fontNut, sfU8(ct.nhan), 13, labelW - 12.0f, laLyDo);
            veChu(g->fontNut, sNhan, 13, x + 22, cy + 5, doTrong(laLyDo ? MAU_DANGER : MAU_MUTED, a), laLyDo);

            bool chuaNhap = (ct.giaTri == "(chưa nhập)");
            bool laTrangThai = !chuaNhap &&
                               (coChua(ct.nhan, "Trạng thái") || coChua(ct.nhan, "Vai trò") ||
                                coChua(ct.nhan, "Loại") || coChua(ct.nhan, "Khóa") ||
                                coChua(ct.giaTri, "đang khóa") || coChua(ct.giaTri, "bình thường"));
            if (laTrangThai && !ct.giaTri.empty())
            {
                sf::Color mc = mauTrangThai(ct.giaTri);
                string sach = lamSachUTF8(ct.giaTri, true);
                vePill(x + 22 + labelW, cy + 3, sach, mc, doTrong(mc, 0.16f), 12, true, a, 10, 22);
            }
            else
            {
                sf::Color mv = chuaNhap ? MAU_WARNING
                             : ((coChua(ct.nhan, "Giá") || coChua(ct.nhan, "Số tiền") || coChua(ct.nhan, "Tiền")) ? MAU_ACCENT : MAU_TEXT);
                sf::String sv = catChoVua(g->fontNut, chuHienThi(ct.giaTri, g->fontNut, true), 14, w - labelW - 46, !chuaNhap);
                veChu(g->fontNut, sv, 14, x + 22 + labelW, cy + 4, doTrong(mv, a),
                      !chuaNhap && (mv == MAU_ACCENT || coChua(ct.nhan, "Mã")));
            }
        }
        cy += rowH;
    }
    return h;
}

// 9.4. Vẽ lưới thẻ hồ sơ nhân viên
float veLuoiHoSo(float x, float y, float w, float yTop, float yBottom, float scrollY, float a)
{
    float yy = y - scrollY;
    if (!g->parsed.chips.empty())
    {
        if (yy + 30.0f >= yTop - 16.0f && yy <= yBottom + 16.0f)
        {
            float cx = x;
            for (const string &ch : g->parsed.chips)
                cx += vePill(cx, yy, ch, MAU_INFO, doTrong(MAU_INFO, 0.16f), 12, true, a, 12, 24) + 8;
        }
        yy += 36;
    }

    int cols = (w >= 860) ? 2 : 1;
    float gap = 16.0f;
    float cardW = (w - gap * (cols - 1)) / cols;
    float cardH = 164.0f;

    const auto &ds = g->parsed.dsHoSo;
    for (size_t i = 0; i < ds.size(); i++)
    {
        float cardX = x + ((int)i % cols) * (cardW + gap);
        float cardY = yy + ((int)i / cols) * (cardH + gap);
        if (cardY + cardH < yTop - 20.0f || cardY > yBottom + 20.0f)
            continue;
        const TheHoSo &hs = ds[i];

        string hoTen, vaiTro, sdt, diaChi, taiKhoan, khoa;
        for (const auto &t : hs.truong)
        {
            if (t.nhan == "Họ tên") hoTen = t.giaTri;
            else if (t.nhan == "Vai trò") vaiTro = t.giaTri;
            else if (t.nhan == "SĐT") sdt = t.giaTri;
            else if (t.nhan == "Địa chỉ") diaChi = t.giaTri;
            else if (t.nhan == "Tài khoản") taiKhoan = t.giaTri;
            else if (coChua(t.nhan, "Khóa")) khoa = t.giaTri;
        }
        sf::Color mcRole = mauTrangThai(vaiTro);
        veTheKinh(cardX, cardY, cardW, cardH, 16, MAU_CARD, MAU_BORDER, a, true, mcRole);

        // Avatar tròn với chữ cái đầu
        veTron(cardX + 40, cardY + 46, 24, doTrong(mcRole, 0.22f * a), doTrong(mcRole, 0.65f * a), 1.4f);
        sf::String ini = sfU8(layChuCaiDau(hoTen));
        float wi = doRong(g->fontNut, ini, 16, true);
        veChu(g->fontNut, ini, 16, cardX + 40 - wi / 2, cardY + 35, doTrong(mcRole, a), true);

        veChu(g->fontNut, catChoVua(g->fontNut, sfU8(hoTen), 17, cardW - 210, true), 17, cardX + 76, cardY + 22, doTrong(MAU_TEXT, a), true);
        float bx = cardX + 76;
        bx += vePill(bx, cardY + 48, hs.ma, MAU_INFO, doTrong(MAU_INFO, 0.14f), 11, true, a, 8, 20) + 6;
        if (!vaiTro.empty())
            bx += vePill(bx, cardY + 48, vaiTro, mcRole, doTrong(mcRole, 0.16f), 11, true, a, 9, 20) + 6;
        if (coChua(khoa, "Đang khóa"))
            vePill(cardX + cardW - 96, cardY + 22, "Đang khóa", MAU_DANGER, doTrong(MAU_DANGER, 0.18f), 11, true, a, 8, 20);

        veHopBo(cardX + 18, cardY + 80, cardW - 36, 1, 0, sf::Color(255, 255, 255, (uint8_t)(18 * a)));
        veChu(g->fontNut, sfU8("SĐT: " + sdt), 13, cardX + 20, cardY + 92, doTrong(MAU_MUTED, a));
        veChu(g->fontNut, catChoVua(g->fontNut, sfU8("Địa chỉ: " + diaChi), 13, cardW - 40), 13, cardX + 20, cardY + 114, doTrong(MAU_MUTED, a));
        veChu(g->fontNut, catChoVua(g->fontNut, sfU8("TK: " + taiKhoan), 12, cardW - 40), 12, cardX + 20, cardY + 136, doTrong(MAU_INFO, 0.9f * a));
    }

    int rows = ((int)ds.size() + cols - 1) / cols;
    return (g->parsed.chips.empty() ? 0 : 36) + rows * (cardH + gap);
}

// 9.5. Vẽ Dashboard Thống kê / Báo cáo tài chính (KPI tiles + Biểu đồ thanh ngang)
float veThongKe(float x, float y, float w, float scrollY, float a)
{
    float yy = y - scrollY;
    float cx = x;
    for (const string &ch : g->parsed.chips)
        cx += vePill(cx, yy, ch, MAU_ACCENT, doTrong(MAU_ACCENT, 0.15f), 12, true, a, 12, 26) + 8;
    if (!g->parsed.chips.empty()) yy += 38;

    // Lưới KPI cards
    const auto &kpis = g->parsed.kpis;
    int cols = (int)min((size_t)4, max((size_t)2, kpis.size()));
    if (kpis.size() == 3) cols = 3;
    float gap = 14.0f;
    float kw = (w - gap * (cols - 1)) / cols;
    float kh = 98.0f;

    for (size_t i = 0; i < kpis.size(); i++)
    {
        float kx = x + ((int)i % cols) * (kw + gap);
        float ky = yy + ((int)i / cols) * (kh + gap);
        const MucKPI &k = kpis[i];
        veTheKinh(kx, ky, kw, kh, 16, MAU_CARD, doTrong(k.mau, 0.35f), a, true, k.mau);
        veTron(kx + kw - 30, ky + 32, 16, doTrong(k.mau, 0.16f * a));
        veIcon(k.icon, kx + kw - 30, ky + 32, 10, k.mau, a);
        veChu(g->fontNut, sfU8(k.nhan), 12, kx + 18, ky + 18, doTrong(MAU_MUTED, a), true);
        sf::String gv = catChoVua(g->fontNut, sfU8(k.giaTri), 21, kw - 36, true);
        veChu(g->fontNut, gv, 21, kx + 18, ky + 48, doTrong(k.mau == MAU_PURPLE ? MAU_TEXT : k.mau, a), true);
    }
    int kRows = ((int)kpis.size() + cols - 1) / cols;
    yy += kRows * (kh + gap) + 6;

    // Biểu đồ thanh ngang + thẻ cần nhập hàng
    bool coBieuDo = !g->parsed.bieuDo.empty();
    bool coCanhBao = !g->parsed.dsCanhBao.empty();
    if (coBieuDo && coCanhBao)
    {
        float w1 = w * 0.52f, w2 = w - w1 - 16.0f;
        float hChart = 56.0f + g->parsed.bieuDo.size() * 44.0f;
        float hAlert = 56.0f + g->parsed.dsCanhBao.size() * 34.0f;
        float hMax = max(hChart, hAlert);

        // Chart card
        veTheKinh(x, yy, w1, hMax, 16, MAU_CARD, MAU_BORDER, a, true, MAU_INFO);
        veChu(g->fontNut, sfU8(g->parsed.tieuDeBieuDo), 15, x + 20, yy + 15, doTrong(MAU_TEXT, a), true);
        double maxV = 1.0;
        for (const auto &b : g->parsed.bieuDo) maxV = max(maxV, b.giaTriSo);
        float by = yy + 52;
        for (const auto &b : g->parsed.bieuDo)
        {
            veChu(g->fontNut, sfU8(b.ten), 13, x + 20, by, doTrong(MAU_TEXT, a));
            sf::String hv = sfU8(b.giaTriHien);
            veChu(g->fontNut, hv, 13, x + w1 - 20 - doRong(g->fontNut, hv, 13, true), by, doTrong(b.mau, a), true);
            float trackW = w1 - 40;
            veHopBo(x + 20, by + 22, trackW, 9, 4.5f, sf::Color(255, 255, 255, (uint8_t)(16 * a)));
            float prog = easeOut(g->tMo / 0.7f);
            float fillW = max(8.0f, trackW * (float)(b.giaTriSo / maxV) * prog);
            veHopBo(x + 20, by + 22, fillW, 9, 4.5f, doTrong(b.mau, a));
            by += 44;
        }

        // Restock alert card
        float ax = x + w1 + 16.0f;
        veTheKinh(ax, yy, w2, hMax, 16, MAU_CARD, doTrong(MAU_WARNING, 0.35f), a, true, MAU_WARNING);
        veIcon(IC_CANH_BAO, ax + 26, yy + 24, 10, MAU_WARNING, a);
        veChu(g->fontNut, catChoVua(g->fontNut, sfU8(g->parsed.tieuDeCanhBao), 14, w2 - 58, true), 14, ax + 44, yy + 15, doTrong(MAU_WARNING, a), true);
        float ay = yy + 50;
        for (const string &cb : g->parsed.dsCanhBao)
        {
            sf::Color mc = coChua(cb, "HẾT") ? MAU_DANGER : MAU_WARNING;
            string gon = lamSachUTF8(cb, true);
            if (gon.rfind("•", 0) == 0) gon = catKhoangTrang(gon.substr(3));
            veHopBo(ax + 16, ay, w2 - 32, 28, 8, doTrong(mc, 0.1f * a));
            veChu(g->fontNut, catChoVua(g->fontNut, sfU8(gon), 12, w2 - 52), 12, ax + 26, ay + 6, doTrong(MAU_TEXT, a));
            ay += 34;
        }
        yy += hMax + 14;
    }
    else if (coBieuDo)
    {
        float hChart = 56.0f + g->parsed.bieuDo.size() * 44.0f;
        veTheKinh(x, yy, w, hChart, 16, MAU_CARD, MAU_BORDER, a, true, MAU_INFO);
        veChu(g->fontNut, sfU8(g->parsed.tieuDeBieuDo), 15, x + 20, yy + 15, doTrong(MAU_TEXT, a), true);
        double maxV = 1.0;
        for (const auto &b : g->parsed.bieuDo) maxV = max(maxV, b.giaTriSo);
        float by = yy + 52;
        for (const auto &b : g->parsed.bieuDo)
        {
            veChu(g->fontNut, sfU8(b.ten), 13, x + 20, by, doTrong(MAU_TEXT, a));
            sf::String hv = sfU8(b.giaTriHien);
            veChu(g->fontNut, hv, 13, x + w - 20 - doRong(g->fontNut, hv, 13, true), by, doTrong(b.mau, a), true);
            float trackW = w - 40;
            veHopBo(x + 20, by + 22, trackW, 9, 4.5f, sf::Color(255, 255, 255, (uint8_t)(16 * a)));
            float prog = easeOut(g->tMo / 0.7f);
            float fillW = max(8.0f, trackW * (float)(b.giaTriSo / maxV) * prog);
            veHopBo(x + 20, by + 22, fillW, 9, 4.5f, doTrong(b.mau, a));
            by += 44;
        }
        yy += hChart + 14;
    }
    return (yy + scrollY) - y;
}

// 9.6. Vẽ Timeline Nhật ký hoạt động (chỉ vẽ các dòng nằm trong vùng nhìn thấy)
float veNhatKy(float x, float y, float w, float yTop, float yBottom, float scrollY, float a)
{
    const auto &logs = g->parsed.logs;
    float headH = 44.0f, rowH = 38.0f;
    float h = max(120.0f, headH + max((size_t)1, logs.size()) * rowH + 16.0f);
    float yy = y - scrollY;

    // Tránh vẽ khung nền khổng lồ hàng nghìn px; chỉ giới hạn phần khung nền quanh vùng hiển thị
    float bgTop = max(yy, yTop - 32.0f);
    float bgBot = min(yy + h, yBottom + 32.0f);
    if (bgBot > bgTop)
        veTheKinh(x, bgTop, w, bgBot - bgTop, 16, MAU_CARD, MAU_BORDER, a, true, yy >= yTop - 20.0f ? MAU_PURPLE : sf::Color::Transparent);

    if (yy + headH >= yTop - 16.0f && yy <= yBottom + 16.0f)
    {
        veIcon(IC_NHAT_KY, x + 28, yy + 24, 10, MAU_PURPLE, a);
        veChu(g->fontNut, sfU8("NHẬT KÝ HOẠT ĐỘNG HỆ THỐNG"), 14, x + 48, yy + 14, doTrong(MAU_TEXT, a), true);
        vePill(x + w - 120, yy + 12, to_string(logs.size()) + " sự kiện", MAU_PURPLE, doTrong(MAU_PURPLE, 0.16f), 11, true, a, 10, 22);
        veHopBo(x + 16, yy + headH, w - 32, 1, 0, sf::Color(255, 255, 255, (uint8_t)(20 * a)));
    }

    float cy = yy + headH + 8;
    if (logs.empty())
    {
        veChu(g->fontNut, sfU8("Chưa có hoạt động nào được ghi lại."), 14, x + 24, cy + 16, doTrong(MAU_MUTED, a));
    }
    else
    {
        int iDau = max(0, (int)std::floor((yTop - 20.0f - cy) / rowH));
        int iCuoi = min((int)logs.size(), (int)std::ceil((yBottom + 20.0f - cy) / rowH) + 1);
        for (int idx = iDau; idx < iCuoi; idx++)
        {
            float rowY = cy + idx * rowH;
            const DongLog &l = logs[(size_t)idx];
            if (idx % 2 == 0)
                veHopBo(x + 12, rowY, w - 24, rowH - 4, 8, sf::Color(255, 255, 255, (uint8_t)(7 * a)));

            sf::Color mc = MAU_INFO;
            if (l.loai == "DANG_NHAP") mc = MAU_SUCCESS;
            else if (l.loai == "DANG_NHAP_SAI" || l.loai == "LOI") mc = MAU_DANGER;
            else if (l.loai == "DON_HANG") mc = MAU_ACCENT;

            veChu(g->fontChu, sfU8(l.thoiGian), 13, x + 22, rowY + 9, doTrong(MAU_MUTED, a));
            vePill(x + 168, rowY + 7, l.loai, mc, doTrong(mc, 0.16f), 11, true, a, 9, 21);
            veChu(g->fontNut, catChoVua(g->fontNut, chuHienThi(l.noiDung, g->fontNut, true), 13, w - 332),
                  13, x + 308, rowY + 9, doTrong(MAU_TEXT, a));
        }
    }
    return h;
}

// 9.6B. Vẽ các hộp cảnh báo / báo lỗi / thông báo thành công / ghi chú đi kèm bên trong màn hình form hoặc chi tiết
float veDanhSachThongDiep(float x, float y, float w, const vector<ThongDiep> &ds, float a,
                          float yTop = -1e6f, float yBottom = 1e6f)
{
    if (ds.empty())
        return 0.0f;

    float tongH = 0.0f;
    float cy = y;
    for (size_t i = 0; i < ds.size(); i++)
    {
        const ThongDiep &td = ds[i];
        sf::Color mc = MAU_INFO;
        LoaiIcon ic = IC_THONG_TIN;
        string nhan = "GHI CHÚ";
        if (td.mucDo == 1)      { mc = MAU_SUCCESS; ic = IC_XAC_NHAN; nhan = "THÀNH CÔNG"; }
        else if (td.mucDo == 2) { mc = MAU_WARNING; ic = IC_CANH_BAO; nhan = "CẢNH BÁO"; }
        else if (td.mucDo == 3) { mc = MAU_DANGER;  ic = IC_TU_CHOI;  nhan = "LỖI DỮ LIỆU"; }

        float wPill = doRong(g->fontNut, sfU8(nhan), 11, true) + 20.0f;
        float textX = x + 56.0f + wPill + 12.0f;
        float maxTextW = max(140.0f, (x + w - 22.0f) - textX);
        vector<sf::String> dong = ngatDongChoVua(g->fontNut, chuHienThi(td.noiDung, g->fontNut, true),
                                                 15, maxTextW, 4, td.mucDo >= 2);
        if (dong.empty())
            dong.push_back(sfU8(td.noiDung));

        float boxH = max(52.0f, 24.0f + (float)dong.size() * 22.0f);
        if (cy + boxH >= yTop - 20.0f && cy <= yBottom + 20.0f)
        {
            sf::Color nenHop = tronMau(MAU_CARD, mc, td.mucDo >= 2 ? 0.18f : 0.11f);
            veTheKinh(x, cy, w, boxH, 14, nenHop, doTrong(mc, td.mucDo >= 2 ? 0.75f : 0.45f), a, true, mc);
            veHopBo(x, cy + 10.0f, 4.0f, boxH - 20.0f, 2.0f, doTrong(mc, a));

            veTron(x + 30.0f, cy + boxH * 0.5f, 14.0f, doTrong(mc, 0.2f * a), doTrong(mc, 0.55f * a), 1.2f);
            veIcon(ic, x + 30.0f, cy + boxH * 0.5f, 8.5f, mc, a);
            vePill(x + 54.0f, cy + (boxH - 22.0f) * 0.5f, nhan, mc, doTrong(mc, 0.18f), 11, true, a, 10.0f, 22.0f);

            float ty = cy + (boxH - (float)dong.size() * 22.0f) * 0.5f + 1.0f;
            sf::Color mauChu = (td.mucDo == 3) ? sf::Color(254, 226, 226)
                             : (td.mucDo == 2 ? sf::Color(254, 243, 199) : MAU_TEXT);
            for (const sf::String &d : dong)
            {
                veChu(g->fontNut, d, 15, textX, ty, doTrong(mauChu, a), td.mucDo >= 2);
                ty += 22.0f;
            }
        }
        cy += boxH + 10.0f;
        tongH += boxH + 10.0f;
    }
    return tongH;
}

// 9.7. Vẽ Hộp thông báo (Modal Card — tự động ngắt dòng để không bao giờ cắt mất nội dung cảnh báo dài)
float veThongBao(float x, float y, float w, float hVung, float a)
{
    sf::Color mc = MAU_INFO;
    LoaiIcon ic = IC_THONG_TIN;
    string tag = "THÔNG BÁO";
    if (g->parsed.mucDoTB == 1) { mc = MAU_SUCCESS; ic = IC_XAC_NHAN; tag = "THÀNH CÔNG"; }
    else if (g->parsed.mucDoTB == 2) { mc = MAU_WARNING; ic = IC_CANH_BAO; tag = "CẢNH BÁO"; }
    else if (g->parsed.mucDoTB == 3) { mc = MAU_DANGER; ic = IC_TU_CHOI; tag = "CÓ LỖI XẢY RA"; }

    float cardW = min(720.0f, w);
    vector<sf::String> cacDongVe;
    for (const string &d : g->parsed.dongTB)
    {
        vector<sf::String> tach = ngatDongChoVua(g->fontNut, chuHienThi(d, g->fontNut, true), 15, cardW - 64.0f, 4);
        for (const sf::String &sd : tach)
            cacDongVe.push_back(sd);
    }

    float cardH = 152.0f + max((size_t)1, cacDongVe.size()) * 25.0f;
    float cx = x + (w - cardW) / 2;
    float cy = y + max(8.0f, (hVung - cardH) / 2 - 8.0f);

    veTheKinh(cx, cy, cardW, cardH, 20, MAU_CARD, doTrong(mc, 0.55f), a, true, mc);
    veTron(cx + cardW / 2, cy + 52, 28, doTrong(mc, 0.18f * a), doTrong(mc, 0.6f * a), 1.6f);
    veIcon(ic, cx + cardW / 2, cy + 52, 15, mc, a);

    float wt = doRong(g->fontNut, sfU8(tag), 12, true) + 24;
    vePill(cx + (cardW - wt) / 2, cy + 90, tag, mc, doTrong(mc, 0.16f), 12, true, a, 12, 22);

    float ty = cy + 124;
    for (const sf::String &sd : cacDongVe)
    {
        float wd = doRong(g->fontNut, sd, 15);
        veChu(g->fontNut, sd, 15, cx + (cardW - wd) / 2, ty, doTrong(MAU_TEXT, a));
        ty += 25;
    }
    return cardH + 20;
}

// 9.8. Vẽ Hero Banner chào mừng / đăng nhập
float veHeroChao(float x, float y, float w, float a)
{
    float cardW = min(680.0f, w);
    float cardH = 228.0f;
    float cx = x + (w - cardW) / 2;
    veTheKinh(cx, y, cardW, cardH, 24, sf::Color(20, 25, 40, 232), doTrong(MAU_ACCENT, 0.35f), a, true, MAU_ACCENT);

    // Huy hiệu tròn ánh kim
    float nhip = 1.0f + 0.04f * sin(g->t * 2.5f);
    veTron(cx + cardW / 2, y + 72, 42 * nhip, doTrong(MAU_ACCENT, 0.12f * a));
    veTron(cx + cardW / 2, y + 72, 32, doTrong(MAU_ACCENT, 0.2f * a), doTrong(MAU_ACCENT, 0.65f * a), 1.6f);
    veLogoCloche(cx + cardW / 2, y + 74, 30, MAU_ACCENT, a);

    sf::String t1 = sfU8("HỆ THỐNG QUẢN LÝ NHÀ HÀNG");
    float w1 = doRong(g->fontNut, t1, 26, true);
    veChu(g->fontNut, t1, 26, cx + (cardW - w1) / 2, y + 124, doTrong(MAU_TEXT, a), true);

    sf::String t2 = sfU8(g->parsed.phuDe);
    float w2 = doRong(g->fontNut, t2, 13);
    veChu(g->fontNut, t2, 13, cx + (cardW - w2) / 2, y + 162, doTrong(MAU_MUTED, a));

    // Hàng pill tính năng (tự canh giữa chính xác)
    string tag1 = "Thực đơn trực quan", tag2 = "Đặt món & Giỏ hàng", tag3 = "Báo cáo doanh thu";
    float wTags = (doRong(g->fontNut, sfU8(tag1), 11, true) + 20) + 8
                + (doRong(g->fontNut, sfU8(tag2), 11, true) + 20) + 8
                + (doRong(g->fontNut, sfU8(tag3), 11, true) + 20);
    float px = cx + (cardW - wTags) / 2;
    px += vePill(px, y + 188, tag1, MAU_ACCENT, doTrong(MAU_ACCENT, 0.12f), 11, true, a, 10, 22) + 8;
    px += vePill(px, y + 188, tag2, MAU_SUCCESS, doTrong(MAU_SUCCESS, 0.12f), 11, true, a, 10, 22) + 8;
    vePill(px, y + 188, tag3, MAU_INFO, doTrong(MAU_INFO, 0.12f), 11, true, a, 10, 22);

    return cardH;
}

// Bộ điều phối vẽ nội dung đã phân tích, có clipping SFML View chuẩn pixel vật lý + cuộn mượt VSync + scrollbar kéo thả
void veKhungNoiDung(float x, float y, float w, float h, sf::Color vienMacDinh)
{
    dungLaiNoiDung();
    float a = easeOut(g->tMo / 0.28f);
    float slide = lamTronPx((1.0f - a) * 14.0f);
    float shake = lamTronPx(sin(g->lac * 65.0f) * g->lac * 16.0f);

    // Căn khung cắt trùng khớp điểm ảnh vật lý để OpenGL không làm nhòe chữ bên trong View
    x = lamTronPx(x + shake);
    y = lamTronPx(y);
    w = lamTronPx(w);
    h = lamTronPx(h);

    g->xKhungCuon = x;
    g->yKhungCuon = y;
    g->wKhungCuon = w;
    g->caoKhungCuon = h;

    // Riêng Hero chào mừng & Thông báo không bọc thêm khung ngoài thừa thãi
    if (g->parsed.kieu == ND_HERO_CHAO)
    {
        veHeroChao(x, y + slide, w, a);
        g->caoNoiDung = 228.0f;
        return;
    }
    if (g->parsed.kieu == ND_THONG_BAO)
    {
        veThongBao(x, y + slide, w, h, a);
        g->caoNoiDung = h;
        return;
    }

    // Thiết lập View cắt gọn trong khung nội dung [x, y, w, h] tỷ lệ đúng 1:1
    sf::View viewCu = g->cuaSo->getView();
    sf::View viewClip(rectF(x, y, w, h));
    viewClip.setViewport(rectF(x / (float)RONG, y / (float)CAO, w / (float)RONG, h / (float)CAO));
    g->cuaSo->setView(viewClip);

    if (g->caoNoiDung > 0.0f)
    {
        float scrollMax = max(0.0f, g->caoNoiDung - h + 10.0f);
        g->cuonDich = kep(g->cuonDich, 0.0f, scrollMax);
    }
    // Nội suy mũ độc lập tần số quét (mượt đều trên cả 60Hz lẫn 120Hz/144Hz)
    float heSoMu = 1.0f - std::exp(-g->doMemCuon * g->dt);
    g->cuon += (g->cuonDich - g->cuon) * heSoMu;
    if (fabs(g->cuon - g->cuonDich) < (0.25f / g->heSoDPI))
        g->cuon = g->cuonDich;

    // Căn vị trí cuộn theo lưới điểm ảnh vật lý để thẻ, pill và chữ di chuyển đồng bộ 100%, không rung lệch
    float cuonVe = lamTronPx(g->cuon);
    float drawY = y + slide;
    float yTop = y;
    float yBottom = y + h;
    float totalH = 0;

    switch (g->parsed.kieu)
    {
    case ND_THUC_DON:
        totalH = veLuoiThucDon(x + 2, drawY + 2, w - 16, yTop, yBottom, cuonVe, a, g->parsed.chips);
        break;

    case ND_HO_SO_LIST:
        totalH = veLuoiHoSo(x + 2, drawY + 2, w - 16, yTop, yBottom, cuonVe, a);
        break;

    case ND_THONG_KE:
        totalH = veThongKe(x + 2, drawY + 2, w - 16, cuonVe, a);
        break;

    case ND_NHAT_KY:
        totalH = veNhatKy(x + 2, drawY + 2, w - 16, yTop, yBottom, cuonVe, a);
        break;

    case ND_CHI_TIET:
    {
        float yy = drawY - cuonVe + 2;
        bool coTruong = !g->parsed.truong.empty();
        bool coBang = !g->parsed.dsDongMon.empty() || !g->parsed.tongTien.empty();
        float cw = w - 16;

        if (coTruong && coBang && cw >= 860)
        {
            float leftW = cw * 0.42f;
            float rightW = cw - leftW - 16.0f;
            float hL = 48.0f + g->parsed.truong.size() * 34.0f + 18.0f;
            float hR = 44.0f + (g->parsed.dsDongMon.empty() ? 58.0f : (28.0f + g->parsed.dsDongMon.size() * 38.0f)) + (g->parsed.tongTien.empty() ? 16.0f : 58.0f);
            float hPair = max(hL, hR);
            veTheTruong(x + 2, yy, leftW, g->parsed.tieuDeChiTiet, g->parsed.nhanChinh, g->parsed.truong,
                        coChua(g->parsed.tieuDeChiTiet, "GIAO HÀNG") ? IC_HOP : IC_DON_HANG, MAU_INFO, a, hPair, yTop, yBottom);
            veBangHoaDon(x + 2 + leftW + 16.0f, yy, rightW, g->parsed.tieuDeBangMon, g->parsed.dsDongMon, g->parsed.tongTien, a, hPair, yTop, yBottom);
            yy += hPair + 12;
            totalH = hPair + 12;
        }
        else
        {
            if (coTruong)
            {
                LoaiIcon ic = IC_THONG_TIN;
                sf::Color ac = MAU_INFO;
                if (g->parsed.mucDoTB == 3) { ic = IC_CANH_BAO; ac = MAU_DANGER; }
                else if (g->parsed.mucDoTB == 2) { ic = IC_CANH_BAO; ac = MAU_WARNING; }
                else if (g->parsed.mucDoTB == 1) { ic = IC_XAC_NHAN; ac = MAU_SUCCESS; }
                else if (coChua(g->parsed.tieuDeChiTiet, "KHÁCH HÀNG") || coChua(g->parsed.tieuDeChiTiet, "TÀI KHOẢN"))
                { ic = IC_KHACH_HANG; ac = MAU_SUCCESS; }
                else if (coChua(g->parsed.tieuDeChiTiet, "NHÂN VIÊN"))
                { ic = IC_NHAN_VIEN; ac = MAU_PURPLE; }
                else if (coChua(g->parsed.tieuDeChiTiet, "MÓN"))
                { ic = IC_THUC_DON; ac = MAU_ACCENT; }
                float hl = veTheTruong(x + 2, yy, cw, g->parsed.tieuDeChiTiet, g->parsed.nhanChinh, g->parsed.truong, ic, ac, a, 0, yTop, yBottom);
                yy += hl + 12;
                totalH += hl + 12;
            }
            if (coBang)
            {
                float hr = veBangHoaDon(x + 2, yy, cw, g->parsed.tieuDeBangMon.empty() ? g->parsed.tieuDeChiTiet : g->parsed.tieuDeBangMon,
                                        g->parsed.dsDongMon, g->parsed.tongTien, a, 0, yTop, yBottom);
                yy += hr + 12;
                totalH += hr + 12;
            }
        }

        // Hiển thị đầy đủ mọi cảnh báo / lỗi / thông báo thành công / ghi chú đi kèm (không bỏ sót dòng nào)
        if (!g->parsed.dsThongDiep.empty())
        {
            float hTD = veDanhSachThongDiep(x + 2, yy, cw, g->parsed.dsThongDiep, a, yTop, yBottom);
            yy += hTD + 4;
            totalH += hTD + 4;
        }

        // Lịch sử đơn hàng (nếu có — dùng ở màn chi tiết khách hàng)
        if (!g->parsed.lichSuDon.empty())
        {
            float ly = yy;
            float lh = 46.0f + g->parsed.lichSuDon.size() * 34.0f + 12.0f;
            if (ly + lh >= yTop - 20.0f && ly <= yBottom + 20.0f)
            {
                veTheKinh(x + 2, ly, cw, lh, 16, MAU_CARD, MAU_BORDER, a, true, MAU_PURPLE);
                veIcon(IC_NHAT_KY, x + 28, ly + 24, 10, MAU_PURPLE, a);
                veChu(g->fontNut, sfU8("LỊCH SỬ ĐƠN HÀNG"), 14, x + 48, ly + 14, doTrong(MAU_TEXT, a), true);
                float ry = ly + 48;
                for (size_t i = 0; i < g->parsed.lichSuDon.size(); i++)
                {
                    if (ry + 34.0f >= yTop - 16.0f && ry <= yBottom + 16.0f)
                    {
                        vector<string> p = tachChuoi(g->parsed.lichSuDon[i], '|');
                        if (i % 2 == 0) veHopBo(x + 14, ry, cw - 28, 30, 8, sf::Color(255, 255, 255, (uint8_t)(8 * a)));
                        float rx = x + 22;
                        for (size_t k = 0; k < p.size(); k++)
                        {
                            string f = catKhoangTrang(p[k]);
                            if (k == 0) rx += vePill(rx, ry + 5, f, MAU_INFO, doTrong(MAU_INFO, 0.15f), 11, true, a, 8, 20) + 10;
                            else if (laChuoiTien(f))
                            {
                                sf::String sf = sfU8(f);
                                veChu(g->fontNut, sf, 13, x + cw - 22 - doRong(g->fontNut, sf, 13, true), ry + 7, doTrong(MAU_ACCENT, a), true);
                            }
                            else if (coChua(f, "Chờ") || coChua(f, "xác nhận") || coChua(f, "thanh toán") || coChua(f, "từ chối") || coChua(f, "hủy"))
                            {
                                sf::Color mc = mauTrangThai(f);
                                rx += vePill(rx, ry + 5, f, mc, doTrong(mc, 0.16f), 11, true, a, 8, 20) + 10;
                            }
                            else
                            {
                                rx += veChu(g->fontNut, sfU8(f), 13, rx, ry + 7, doTrong(MAU_MUTED, a)) + 16;
                            }
                        }
                    }
                    ry += 34;
                }
            }
            totalH += lh + 16;
        }
        break;
    }

    default: // ND_VAN_BAN
    {
        float cw = w - 16;
        float hBox = max(h - 6, 40.0f + g->parsed.dongVB.size() * g->caoDongVB);
        float topBox = drawY - cuonVe;
        float bgTop = max(topBox, yTop - 32.0f);
        float bgBot = min(topBox + hBox, yBottom + 32.0f);
        if (bgBot > bgTop)
            veTheKinh(x + 2, bgTop, cw, bgBot - bgTop, 16, MAU_CARD, vienMacDinh, a, true);

        float ly0 = topBox + 18.0f;
        int iDau = max(0, (int)std::floor((yTop - 16.0f - ly0) / g->caoDongVB));
        int iCuoi = min((int)g->parsed.dongVB.size(), (int)std::ceil((yBottom + 16.0f - ly0) / g->caoDongVB) + 1);
        for (int idx = iDau; idx < iCuoi; idx++)
        {
            float ly = ly0 + idx * g->caoDongVB;
            const auto &d = g->parsed.dongVB[(size_t)idx];
            if (d.duongKe)
                veHopBo(x + 22, ly + 8, cw - 44, 1, 0, sf::Color(255, 255, 255, (uint8_t)(22 * a)));
            else
                veChu(g->fontChu, d.chu, CO_CHU_NOI_DUNG, x + 22, ly, doTrong(d.mau, a));
        }
        totalH = hBox;
        break;
    }
    }

    g->caoNoiDung = totalH;
    float scrollMaxSau = max(0.0f, totalH - h + 10.0f);
    g->cuonDich = kep(g->cuonDich, 0.0f, scrollMaxSau);
    g->cuaSo->setView(viewCu);

    // Thanh cuộn hiện đại bên phải (hỗ trợ kéo thả trực tiếp bằng chuột)
    if (totalH > h + 4)
    {
        float trackH = h - 16;
        float thumbH = max(36.0f, trackH * (h / totalH));
        float ratio = kep(cuonVe / max(1.0f, scrollMaxSau), 0.0f, 1.0f);
        float thumbY = y + 8 + (trackH - thumbH) * ratio;
        bool hoverBar = g->dangKeoThanhCuon ||
                        (g->chuotX >= x + w - 16.0f && g->chuotX <= x + w + 6.0f && g->chuotY >= y && g->chuotY <= y + h);
        veHopBo(x + w - 7, y + 8, 5, trackH, 2.5f, sf::Color(255, 255, 255, hoverBar ? 32 : 20));
        veHopBo(x + w - (hoverBar ? 9.0f : 8.0f), thumbY, hoverBar ? 8.0f : 6.0f, thumbH, 4.0f,
                doTrong(MAU_ACCENT, g->dangKeoThanhCuon ? 1.0f : (hoverBar ? 0.92f : 0.75f)));
    }
}

// ============================================================
// 10. NÚT BẤM, THẺ DASHBOARD & HÀNG BẢNG DỮ LIỆU
// ============================================================
void chuanBiNut(Nut &n, const string &nhanGoc)
{
    n.nhanGoc = nhanGoc;
    string phanChu = boSoThuTu(nhanGoc, n.so);
    phanChu = lamSachUTF8(phanChu, true);

    // Tách badge thông báo (vd: "Quản lý đơn hàng   2 đơn online chờ xác nhận")
    size_t posCho = phanChu.find("đơn online chờ");
    if (posCho != string::npos)
    {
        size_t l = posCho;
        while (l > 0 && phanChu[l - 1] == ' ') l--;
        while (l > 0 && isdigit((unsigned char)phanChu[l - 1])) l--;
        n.badge = catKhoangTrang(phanChu.substr(l));
        phanChu = catKhoangTrang(phanChu.substr(0, l));
    }
    else
    {
        // Tách "(2)" cuối dòng nếu có
        size_t mo = phanChu.rfind('('), dong = phanChu.rfind(')');
        if (mo != string::npos && dong == phanChu.size() - 1 && dong > mo)
        {
            string trong = phanChu.substr(mo + 1, dong - mo - 1);
            bool toanSo = !trong.empty();
            for (char c : trong) if (!isdigit((unsigned char)c)) toanSo = false;
            if (toanSo)
            {
                n.badge = trong + " chờ";
                phanChu = catKhoangTrang(phanChu.substr(0, mo));
            }
        }
    }

    // Kiểm tra hàng bảng dữ liệu (có dấu '|')
    if (phanChu.find('|') != string::npos)
    {
        vector<string> p = tachChuoi(phanChu, '|');
        for (const string &f : p)
        {
            string sf = catKhoangTrang(f);
            if (!sf.empty()) n.cot.push_back(sf);
        }
        if (n.cot.size() >= 2)
            n.laHangBang = true;
    }

    n.tieuDeSach = phanChu;
    n.icon = doanIconTuChu(phanChu);

    if (coChua(phanChu, "Quay lại") || coChua(phanChu, "Đăng xuất") || coChua(phanChu, "Thoát") ||
        phanChu == "Không" || coChua(phanChu, "Hủy bỏ") || coChua(phanChu, "Từ chối") || coChua(phanChu, "Xóa món"))
        n.loai = NUT_NGUY_HIEM;
    else if (coChua(phanChu, "Trang sau") || coChua(phanChu, "Trang trước"))
        n.loai = NUT_CHUYEN_TRANG;
    else if (phanChu == "Có" || coChua(phanChu, "Xác nhận") || coChua(phanChu, "Hoàn tất") ||
             coChua(phanChu, "Tiếp tục") || coChua(phanChu, "LƯU") || coChua(phanChu, "Đăng nhập"))
        n.loai = NUT_DONG_Y;
    else if (coChua(phanChu, "Quản lý") || coChua(phanChu, "Thêm") || coChua(phanChu, "Tạo đơn"))
        n.loai = NUT_PRIMARY;
    else
        n.loai = NUT_THUONG;
}

sf::Color mauAccentNut(LoaiNut loai)
{
    switch (loai)
    {
    case NUT_NGUY_HIEM:    return MAU_DANGER;
    case NUT_DONG_Y:       return MAU_SUCCESS;
    case NUT_CHUYEN_TRANG: return MAU_INFO;
    case NUT_PRIMARY:      return MAU_ACCENT;
    default:               return MAU_PURPLE;
    }
}

void veNut(Nut &n, bool dangChon, float hienDan, float treXuatHien)
{
    float a = easeOut((g->tMo - treXuatHien) / 0.32f);
    if (a <= 0) return;
    a *= hienDan;

    sf::Color ac = mauAccentNut(n.loai);
    float lift = -2.5f * n.hover + 2.0f * n.nhan_;
    float x = n.x;
    float y = n.y + (1 - a) * 16.0f + lift;
    float w = n.w;
    float h = n.h;

    sf::Color nen = tronMau(MAU_CARD, doTrong(ac, 0.22f), n.hover * 0.7f);
    if (n.loe > 0.01f) nen = tronMau(nen, sf::Color(255, 255, 255, 210), n.loe * 0.45f);
    sf::Color vien = dangChon ? tronMau(ac, sf::Color::White, 0.35f + 0.35f * sin(g->t * 5))
                              : tronMau(MAU_BORDER, doTrong(ac, 0.8f), n.hover);

    veHopBo(x + 2, y + 6 - 3 * n.nhan_, w, h, 14, sf::Color(0, 0, 0, (uint8_t)(75 * a)));
    if (n.hover > 0.02f)
        veHopBo(x - 3, y - 3, w + 6, h + 6, 17, doTrong(ac, 0.14f * n.hover * a));
    veHopBo(x, y, w, h, 14, doTrong(nen, a), doTrong(vien, a), dangChon ? 1.8f : 1.0f);
    // Vạch nhấn trái khi hover / chọn
    if (n.hover > 0.02f || dangChon)
        veHopBo(x, y + 12, 3.5f, h - 24, 2, doTrong(ac, max(n.hover, dangChon ? 0.85f : 0.0f) * a));

    // ---- 1) KIỂU HÀNG BẢNG DỮ LIỆU (Order / Customer / Transaction / Dish picker) ----
    if (n.laHangBang)
    {
        float cx = x + 16;
        if (!n.so.empty())
            cx += vePill(cx, y + (h - 22) / 2, n.so, ac, doTrong(ac, 0.16f), 11, true, a, 8, 22) + 10;

        string giaStr;
        for (size_t i = 0; i < n.cot.size(); i++)
            if (laChuoiTien(n.cot[i])) { giaStr = n.cot[i]; break; }
        float rightLimit = x + w - 34;
        if (!giaStr.empty())
        {
            sf::String sg = sfU8(giaStr);
            float wg = doRong(g->fontNut, sg, 14, true);
            veChu(g->fontNut, sg, 14, rightLimit - wg, y + (h - 18) / 2, doTrong(MAU_ACCENT, a), true);
            rightLimit -= wg + 16;
        }

        for (size_t i = 0; i < n.cot.size(); i++)
        {
            const string &f = n.cot[i];
            if (f == giaStr) continue;
            if (cx >= rightLimit - 40) break;

            if (i == 0 && laMaCode(f))
            {
                cx += vePill(cx, y + (h - 22) / 2, f, MAU_INFO, doTrong(MAU_INFO, 0.15f), 11, true, a, 9, 22) + 10;
            }
            else if (coChua(f, "Chờ") || coChua(f, "Đã xác nhận") || coChua(f, "Đã thanh toán") ||
                     coChua(f, "từ chối") || coChua(f, "Đã hủy") || coChua(f, "khóa") ||
                     coChua(f, "QUẢN LÝ") || coChua(f, "PHỤC VỤ") ||
                     coChua(f, "Đặt online") || coChua(f, "Tại quầy") || f == "Thu" || f == "Chi")
            {
                sf::Color mc = mauTrangThai(f);
                cx += vePill(cx, y + (h - 22) / 2, f, mc, doTrong(mc, 0.16f), 11, true, a, 9, 22) + 10;
            }
            else if (coChua(f, "Còn:"))
            {
                sf::Color mc = (coChua(f, ": 0")) ? MAU_DANGER : MAU_SUCCESS;
                cx += vePill(cx, y + (h - 22) / 2, f, mc, doTrong(mc, 0.14f), 11, true, a, 9, 22) + 10;
            }
            else
            {
                bool laTen = (i == 0 || (i == 1 && laMaCode(n.cot[0])));
                sf::String sf = catChoVua(g->fontNut, sfU8(f), laTen ? 14 : 12, rightLimit - cx - 8, laTen);
                float wf = veChu(g->fontNut, sf, laTen ? 14 : 12, cx, y + (h - (laTen ? 18 : 15)) / 2,
                                 doTrong(laTen ? MAU_TEXT : MAU_MUTED, a), laTen);
                cx += wf + 14;
            }
        }
        sf::String chev = sf::String((KyTu32)0x203A);
        veChu(g->fontNut, chev, 22, x + w - 22 + 3 * n.hover, y + h / 2 - 15, doTrong(ac, (0.55f + 0.45f * n.hover) * a));
        return;
    }

    // ---- 2) KIỂU THẺ DASHBOARD LỚN (Menu chính / Submenu) ----
    if (n.laCard)
    {
        float rIcon = 24;
        veTron(x + 42, y + h / 2, rIcon, doTrong(ac, (0.14f + 0.12f * n.hover) * a), doTrong(ac, 0.45f * a), 1.2f);
        veIcon(n.icon, x + 42, y + h / 2, 13, ac, a);

        vector<sf::String> dong = ngatDongChoVua(g->fontNut, sfU8(n.tieuDeSach), 16, w - 122, 2, true);
        float dy = y + (h - dong.size() * 21) / 2 - (n.badge.empty() ? 0 : 10);
        for (const sf::String &d : dong)
        {
            veChu(g->fontNut, d, 16, x + 80, dy, doTrong(MAU_TEXT, a), true);
            dy += 21;
        }
        if (!n.badge.empty())
            vePill(x + 80, dy + 4, n.badge, MAU_WARNING, doTrong(MAU_WARNING, 0.18f), 11, true, a, 10, 20);

        if (!n.so.empty())
            vePill(x + w - 42, y + 12, n.so, MAU_MUTED, sf::Color(255, 255, 255, 16), 11, true, a, 9, 20);

        sf::String chev = sf::String((KyTu32)0x203A);
        veChu(g->fontNut, chev, 24, x + w - 28 + 4 * n.hover, y + h - 38, doTrong(ac, (0.4f + 0.6f * n.hover) * a));
        return;
    }

    // ---- 3) KIỂU NÚT PILL GỌN (Thanh công cụ dưới / hộp xác nhận) ----
    float cx = x + 14;
    if (!n.so.empty() && w >= 170)
        cx += vePill(cx, y + (h - 20) / 2, n.so, ac, doTrong(ac, 0.16f), 11, true, a, 7, 20) + 8;
    else
    {
        veIcon(n.icon, cx + 10, y + h / 2, 9, ac, a);
        cx += 28;
    }
    sf::String chu = catChoVua(g->fontNut, sfU8(n.tieuDeSach), CO_CHU_NUT, x + w - cx - 20, true);
    veChu(g->fontNut, chu, CO_CHU_NUT, cx, y + (h - CO_CHU_NUT * 1.25f) / 2, doTrong(MAU_TEXT, a), true);
    if (!n.badge.empty() && w >= 240)
    {
        float wb = doRong(g->fontNut, sfU8(n.badge), 10, true) + 14;
        vePill(x + w - wb - 10, y + (h - 18) / 2, n.badge, MAU_WARNING, doTrong(MAU_WARNING, 0.2f), 10, true, a, 7, 18);
    }
}

void capNhatNut(Nut &n, bool dangHover, bool dangNhan)
{
    float k = min(1.0f, g->dt * 15.0f);
    n.hover += ((dangHover ? 1.0f : 0.0f) - n.hover) * k;
    n.nhan_ += ((dangNhan ? 1.0f : 0.0f) - n.nhan_) * min(1.0f, g->dt * 24.0f);
    n.loe = max(0.0f, n.loe - g->dt * 3.8f);
}

void ketThucKhung()
{
    veHieuUng();
    g->cuaSo->display();
}

} // namespace

// ============================================================
// 11. CÁC HÀM CÔNG KHAI (GIỮ NGUYÊN CHỮ KÝ TRONG GiaoDien.h)
// ============================================================
namespace GiaoDien
{

void khoiDong()
{
    khoiTao();
}

void ketThuc()
{
    if (!g) return;
    batDauManHinh("Tạm biệt!");
    sf::Clock c;
    while (c.getElapsedTime().asSeconds() < 0.85f && g->cuaSo->isOpen())
    {
        SuKien sk;
        while (laySuKien(*g->cuaSo, sk))
            if (sk.loai == SK_DONG) break;
        capNhatThoiGian();
        g->cuaSo->clear();
        veNen();
        veThanhTren();
        float mo = kep(c.getElapsedTime().asSeconds() / 0.85f, 0, 1);
        veGradient(0, 0, (float)RONG, (float)CAO,
                   sf::Color(0, 0, 0, (uint8_t)(255 * mo)), sf::Color(0, 0, 0, (uint8_t)(255 * mo)),
                   sf::Color(0, 0, 0, (uint8_t)(255 * mo)), sf::Color(0, 0, 0, (uint8_t)(255 * mo)));
        ketThucKhung();
    }
    cout.rdbuf(g->coutCu);
    g->cuaSo->close();
    delete g->cuaSo;
    g->cuaSo = nullptr;
    delete g;
    g = nullptr;
}

void xoaNoiDung()
{
    khoiTao();
    if (g->boDem.noiDung.capacity() > 32768)
        string().swap(g->boDem.noiDung);
    else
        g->boDem.noiDung.clear();
    g->boDem.phienBan++;
    g->cuon = g->cuonDich = 0;
}

int chonMenu(const string &tieuDe, const vector<string> &cacLuaChon,
             int viTriBatDau, bool choPhepEsc, const string &noiDungPhu)
{
    khoiTao();
    if (cacLuaChon.empty()) return -1;

    xoaNoiDung();
    if (!noiDungPhu.empty())
        cout << noiDungPhu;
    dungLaiNoiDung();
    bool coNoiDung = (g->parsed.kieu != ND_RONG);

    // Tách tên vai trò từ tiêu đề chào (nếu có) để hiển thị pill góc phải navbar
    string rolePill;
    if (coChua(tieuDe, "QUẢN LÝ") && coChua(tieuDe, "Xin chào")) rolePill = "QUẢN LÝ";
    else if (coChua(tieuDe, "PHỤC VỤ") && coChua(tieuDe, "Xin chào")) rolePill = "PHỤC VỤ";
    else if (coChua(tieuDe, "KHÁCH HÀNG") && coChua(tieuDe, "Xin chào")) rolePill = "KHÁCH HÀNG";

    int n = (int)cacLuaChon.size();
    vector<Nut> nut(n);
    bool coHangBang = false;
    for (int i = 0; i < n; i++)
    {
        chuanBiNut(nut[i], cacLuaChon[i]);
        if (nut[i].laHangBang) coHangBang = true;
    }

    float noiDungX = 30.0f, noiDungY = Y_NOI_DUNG, noiDungW = RONG - 60.0f, noiDungH = 0.0f;
    bool menuCoCuon = false;
    float menuY0 = Y_NOI_DUNG + 4.0f, menuVungH = CAO - menuY0 - 16.0f, menuTongH = 0.0f;
    float cuonMenu = 0.0f, cuonMenuDich = 0.0f, doMemMenu = 22.0f;
    vector<float> yGocNut;

    // ---- Tính bố cục thông minh theo từng loại màn hình ----
    if (g->parsed.kieu == ND_HERO_CHAO)
    {
        noiDungY = 128.0f;
        noiDungH = 236.0f;
        float wBtn = 420.0f, hBtn = 56.0f, gap = 14.0f;
        float bx = (RONG - wBtn) / 2;
        float by = noiDungY + noiDungH + 34.0f;
        for (int i = 0; i < n; i++)
        {
            nut[i].x = bx; nut[i].y = by + i * (hBtn + gap);
            nut[i].w = wBtn; nut[i].h = hBtn;
            nut[i].laCard = true;
        }
    }
    else if (!coNoiDung)
    {
        if (coHangBang)
        {
            // Danh sách dữ liệu dạng hàng bảng rộng đẹp (tự động bật cuộn mượt nếu danh sách dài quá chiều cao cửa sổ)
            float hRow = n <= 8 ? 50.0f : 44.0f;
            float gap = 8.0f;
            float tongH = n * hRow + (n - 1) * gap;
            menuCoCuon = (tongH > menuVungH - 8.0f);
            menuTongH = tongH + 16.0f;
            float tongW = menuCoCuon ? (RONG - 78.0f) : (RONG - 60.0f);
            float y0 = menuCoCuon ? (menuY0 + 6.0f) : (Y_NOI_DUNG + max(8.0f, (CAO - Y_NOI_DUNG - tongH - 20) / 2));
            yGocNut.resize(n);
            for (int i = 0; i < n; i++)
            {
                nut[i].x = 30.0f;
                nut[i].y = yGocNut[i] = y0 + i * (hRow + gap);
                nut[i].w = tongW; nut[i].h = hRow;
            }
        }
        else
        {
            // Dashboard thẻ lớn 2 hoặc 3 cột
            int soCot = n >= 6 ? 3 : (n >= 4 ? 2 : 1);
            int soHang = (n + soCot - 1) / soCot;
            float gap = 18.0f;
            float tongW = soCot == 1 ? 560.0f : (soCot == 2 ? 860.0f : RONG - 80.0f);
            float wCard = (tongW - gap * (soCot - 1)) / soCot;
            float hCard = soCot == 1 ? 74.0f : 96.0f;
            float tongH = soHang * hCard + (soHang - 1) * gap;
            menuCoCuon = (tongH > menuVungH - 8.0f);
            menuTongH = tongH + 20.0f;
            float x0 = (RONG - tongW) / 2;
            float y0 = menuCoCuon ? (menuY0 + 8.0f) : (Y_NOI_DUNG + max(18.0f, (CAO - Y_NOI_DUNG - tongH - 20) / 2));
            yGocNut.resize(n);
            for (int i = 0; i < n; i++)
            {
                int row = i / soCot, col = i % soCot;
                nut[i].x = x0 + col * (wCard + gap);
                nut[i].y = yGocNut[i] = y0 + row * (hCard + gap);
                nut[i].w = wCard; nut[i].h = hCard;
                nut[i].laCard = true;
            }
        }
    }
    else
    {
        // Có nội dung phía trên -> dock nút gọn phía dưới cho nội dung rộng rãi nhất!
        // Nếu là hàng bảng dữ liệu (VD: chọn món bỏ giỏ hàng), tối đa 2 cột rộng để không cắt tên món/giá.
        int maxPerRow = coHangBang ? ((n <= 2) ? 1 : 2) : ((n <= 4) ? n : ((n <= 8) ? (n + 1) / 2 : 5));
        int soHang = (n + maxPerRow - 1) / maxPerRow;
        float hBtn = coHangBang ? 42.0f : 44.0f;
        float gap = coHangBang ? 8.0f : 10.0f;
        float dockH = soHang * hBtn + (soHang - 1) * gap;
        float y0 = CAO - dockH - 20.0f;
        noiDungH = max(180.0f, y0 - 16.0f - Y_NOI_DUNG);

        float dockW = RONG - 60.0f;
        for (int r = 0; r < soHang; r++)
        {
            int start = r * maxPerRow;
            int end = min(start + maxPerRow, n);
            int cnt = end - start;
            float wBtn = (dockW - gap * (cnt - 1)) / cnt;
            for (int i = start; i < end; i++)
            {
                nut[i].x = 30.0f + (i - start) * (wBtn + gap);
                nut[i].y = y0 + r * (hBtn + gap);
                nut[i].w = wBtn; nut[i].h = hBtn;
            }
        }
    }

    int chon = max(0, min(viTriBatDau, n - 1));
    int dangNhan = -1, ketQua = -1;
    float tChon = 0;
    bool dungBanPhim = false;

    string tdHien = tieuDe.empty() ? doanTieuDeTho(g->boDem.noiDung) : tieuDe;
    if (g->parsed.kieu == ND_HERO_CHAO) tdHien = "";
    batDauManHinh(tdHien);

    auto kichHoat = [&](int i, float px, float py)
    {
        if (ketQua >= 0) return;
        ketQua = i; chon = i; tChon = 0; nut[i].loe = 1.0f;
        banHat(px, py, mauAccentNut(nut[i].loai), 24, 300);
    };

    auto duaNutVaoKhung = [&](int idx)
    {
        if (!menuCoCuon || idx < 0 || idx >= n) return;
        float topN = yGocNut[idx] - menuY0;
        float botN = topN + nut[idx].h;
        float maxC = max(0.0f, menuTongH - menuVungH);
        if (topN - 10.0f < cuonMenuDich)
            cuonMenuDich = max(0.0f, topN - 10.0f);
        else if (botN + 12.0f > cuonMenuDich + menuVungH)
            cuonMenuDich = min(maxC, botN + 12.0f - menuVungH);
    };

    while (true)
    {
        bool trongKhungMenu = !menuCoCuon || (g->chuotY >= menuY0 && g->chuotY <= menuY0 + menuVungH);
        int hover = -1;
        if (!dungBanPhim && ketQua < 0 && trongKhungMenu)
            for (int i = 0; i < n; i++)
                if (nut[i].chua(g->chuotX, g->chuotY)) hover = i;

        SuKien sk;
        while (laySuKien(*g->cuaSo, sk))
        {
            xuLySuKienChung(sk);
            if (ketQua >= 0) continue;
            if (coNoiDung && xuLySuKienThanhCuon(sk))
                continue;

            bool skTrongMenu = !menuCoCuon || (sk.y >= menuY0 && sk.y <= menuY0 + menuVungH);
            if (sk.loai == SK_CHUOT_DI)
            {
                dungBanPhim = false;
                hover = -1;
                if (skTrongMenu)
                    for (int i = 0; i < n; i++)
                        if (nut[i].chua(sk.x, sk.y)) hover = i;
                if (hover >= 0) chon = hover;
            }
            else if (sk.loai == SK_CHUOT_XUONG && sk.chuotTrai)
            {
                dungBanPhim = false;
                if (skTrongMenu)
                    for (int i = 0; i < n; i++)
                        if (nut[i].chua(sk.x, sk.y)) dangNhan = i;
            }
            else if (sk.loai == SK_CHUOT_LEN && sk.chuotTrai)
            {
                if (dangNhan >= 0 && skTrongMenu && nut[dangNhan].chua(sk.x, sk.y))
                    kichHoat(dangNhan, sk.x, sk.y);
                dangNhan = -1;
            }
            else if (sk.loai == SK_CUON)
            {
                if (menuCoCuon)
                {
                    bool laTrackpad = fabs(sk.cuon) < 0.95f;
                    doMemMenu = laTrackpad ? 30.0f : 20.0f;
                    cuonMenuDich = kep(cuonMenuDich - (laTrackpad ? sk.cuon * 64.0f : sk.cuon * 84.0f),
                                       0.0f, max(0.0f, menuTongH - menuVungH));
                }
                else
                {
                    cuonNoiDung(sk.cuon, true);
                }
            }
            else if (sk.loai == SK_PHIM)
            {
                dungBanPhim = true;
                if (sk.phim == sf::Keyboard::Key::Up || sk.phim == sf::Keyboard::Key::Left)
                {
                    chon = (chon - 1 + n) % n;
                    duaNutVaoKhung(chon);
                }
                else if (sk.phim == sf::Keyboard::Key::Down || sk.phim == sf::Keyboard::Key::Right || sk.phim == sf::Keyboard::Key::Tab)
                {
                    chon = (chon + 1) % n;
                    duaNutVaoKhung(chon);
                }
                else if (sk.phim == sf::Keyboard::Key::PageUp)
                {
                    if (menuCoCuon) cuonMenuDich = kep(cuonMenuDich - 240.0f, 0.0f, max(0.0f, menuTongH - menuVungH));
                    else cuonNoiDung(240.0f);
                }
                else if (sk.phim == sf::Keyboard::Key::PageDown)
                {
                    if (menuCoCuon) cuonMenuDich = kep(cuonMenuDich + 240.0f, 0.0f, max(0.0f, menuTongH - menuVungH));
                    else cuonNoiDung(-240.0f);
                }
                else if (sk.phim == sf::Keyboard::Key::Home)
                {
                    if (menuCoCuon) cuonMenuDich = 0.0f;
                    else g->cuonDich = 0.0f;
                }
                else if (sk.phim == sf::Keyboard::Key::End)
                {
                    if (menuCoCuon) cuonMenuDich = max(0.0f, menuTongH - menuVungH);
                    else if (g->caoNoiDung > 0) g->cuonDich = max(0.0f, g->caoNoiDung - noiDungH + 10.0f);
                }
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
                            if (nut[i].so == so) { kichHoat(i, nut[i].x + nut[i].w / 2, nut[i].y + nut[i].h / 2); break; }
                    }
                }
            }
            else if (sk.loai == SK_KY_TU && sk.kyTu >= '0' && sk.kyTu <= '9')
            {
                string so(1, (char)sk.kyTu);
                for (int i = 0; i < n; i++)
                    if (nut[i].so == so) { kichHoat(i, nut[i].x + nut[i].w / 2, nut[i].y + nut[i].h / 2); break; }
            }
        }

        capNhatThoiGian();
        if (menuCoCuon)
        {
            float maxC = max(0.0f, menuTongH - menuVungH);
            cuonMenuDich = kep(cuonMenuDich, 0.0f, maxC);
            cuonMenu += (cuonMenuDich - cuonMenu) * (1.0f - std::exp(-doMemMenu * g->dt));
            if (fabs(cuonMenu - cuonMenuDich) < (0.25f / g->heSoDPI))
                cuonMenu = cuonMenuDich;
            float cuonVe = lamTronPx(cuonMenu);
            for (int i = 0; i < n; i++)
                nut[i].y = yGocNut[i] - cuonVe;
        }
        if (ketQua >= 0)
        {
            tChon += g->dt;
            if (tChon > 0.24f) { datConTro(0); return ketQua; }
        }
        datConTro(hover >= 0 ? 1 : 0);

        for (int i = 0; i < n; i++)
            capNhatNut(nut[i], i == hover || (ketQua < 0 && dungBanPhim && i == chon), i == dangNhan && i == hover);

        g->cuaSo->clear();
        veNen();
        veThanhTren(rolePill);
        if (coNoiDung)
            veKhungNoiDung(noiDungX, noiDungY, noiDungW, noiDungH, MAU_BORDER);

        float mo = ketQua >= 0 ? 1.0f - easeOut(tChon / 0.24f) * 0.55f : 1.0f;
        if (menuCoCuon)
        {
            float vx = 20.0f, vy = lamTronPx(menuY0), vw = RONG - 40.0f, vh = lamTronPx(menuVungH);
            sf::View viewCu = g->cuaSo->getView();
            sf::View viewMenu(rectF(vx, vy, vw, vh));
            viewMenu.setViewport(rectF(vx / (float)RONG, vy / (float)CAO, vw / (float)RONG, vh / (float)CAO));
            g->cuaSo->setView(viewMenu);
            for (int i = 0; i < n; i++)
            {
                if (nut[i].y + nut[i].h < vy - 20.0f || nut[i].y > vy + vh + 20.0f)
                    continue;
                veNut(nut[i], i == chon && (dungBanPhim || hover < 0), i == ketQua ? 1.0f : mo, 0.02f * min(i, 10));
            }
            g->cuaSo->setView(viewCu);

            float maxC = max(1.0f, menuTongH - menuVungH);
            float trackH = vh - 12.0f;
            float thumbH = max(36.0f, trackH * (vh / menuTongH));
            float thumbY = vy + 6.0f + (trackH - thumbH) * kep(cuonMenu / maxC, 0.0f, 1.0f);
            veHopBo(RONG - 35.0f, vy + 6.0f, 5.0f, trackH, 2.5f, sf::Color(255, 255, 255, 22));
            veHopBo(RONG - 36.0f, thumbY, 7.0f, thumbH, 3.5f, doTrong(MAU_ACCENT, 0.8f));
        }
        else
        {
            for (int i = 0; i < n; i++)
                veNut(nut[i], i == chon && (dungBanPhim || hover < 0), i == ketQua ? 1.0f : mo, 0.025f * min(i, 10));
        }
        ketThucKhung();
        if (ketQua < 0)
            nghiNeuNhanRoi(menuCoCuon && fabs(cuonMenu - cuonMenuDich) > (0.3f / g->heSoDPI));
    }
}

string nhapDong(const string &loiNhac)
{
    khoiTao();
    string nhap;
    bool laMatKhau = coChua(loiNhac, "Mật khẩu") || coChua(loiNhac, "mật khẩu") || coChua(loiNhac, "Mat khau");
    bool hienMatKhau = false;
    bool batTelex = !laMatKhau && macDinhBatTelex(loiNhac);

    dungLaiNoiDung();
    bool coCanhBaoNhap = (g->parsed.mucDoTB >= 2 && !g->parsed.canhBaoNhap.empty());
    sf::Color mauCanhBaoNhap = (g->parsed.mucDoTB == 3) ? MAU_DANGER : MAU_WARNING;
    if (g->parsed.mucDoTB >= 2)
        g->lac = 0.42f;

    string td = doanTieuDeTho(g->boDem.noiDung);
    float lacGiu = g->lac;
    batDauManHinh(td.empty() ? "Nhập thông tin" : td);
    g->tMo = 0.35f;
    g->lac = lacGiu;
    bool daCuonXuongCuoi = false;

    const float hThanh = coCanhBaoNhap ? 150.0f : 128.0f;
    const float yThanh = CAO - hThanh - 20.0f;
    const float wOk = 166.0f, wHuy = 122.0f, gapNut = 12.0f;
    float oX = 52.0f, oY = yThanh + (coCanhBaoNhap ? 78.0f : 56.0f);
    float oW = RONG - 104.0f - (wOk + wHuy + gapNut + 14.0f), oH = 48.0f;

    Nut nutOk;
    chuanBiNut(nutOk, "Xác nhận");
    nutOk.loai = NUT_DONG_Y;
    nutOk.icon = IC_XAC_NHAN;
    nutOk.x = oX + oW + 14.0f; nutOk.y = oY; nutOk.w = wOk; nutOk.h = oH;

    Nut nutHuy;
    chuanBiNut(nutHuy, "Hủy");
    nutHuy.loai = NUT_NGUY_HIEM;
    nutHuy.icon = IC_QUAY_LAI;
    nutHuy.x = nutOk.x + wOk + gapNut; nutHuy.y = oY; nutHuy.w = wHuy; nutHuy.h = oH;

    sf::String nhacHien = chuHienThi(catKhoangTrang(loiNhac), g->fontNut, true);
    bool dangNhan = false, dangNhanHuy = false, daGui = false, daHuy = false;
    float tGui = 0, tGo = 0;

    while (true)
    {
        bool dangKetThuc = daGui || daHuy;
        bool hoverOk = !dangKetThuc && nutOk.chua(g->chuotX, g->chuotY);
        bool hoverHuy = !dangKetThuc && nutHuy.chua(g->chuotX, g->chuotY);
        bool hoverO = g->chuotX >= oX && g->chuotX <= oX + oW && g->chuotY >= oY && g->chuotY <= oY + oH;
        float xXoa = oX + oW - (laMatKhau ? 56.0f : 24.0f);
        bool hoverMat = laMatKhau && g->chuotX >= oX + oW - 40 && g->chuotX <= oX + oW && hoverO;
        bool hoverXoa = !nhap.empty() && hoverO && fabs(g->chuotX - xXoa) <= 14.0f;
        float tlW = 166.0f, tlH = 26.0f, tlX = RONG - 52.0f - tlW, tlY = yThanh + 16.0f;
        bool hoverTelex = !laMatKhau && g->chuotX >= tlX && g->chuotX <= tlX + tlW &&
                          g->chuotY >= tlY && g->chuotY <= tlY + tlH;

        auto hieuUngGo = [&](uint32_t c)
        {
            if (c < 32 || c == 127 || (c >= 0xF700 && c <= 0xF8FF))
                return;
            chenKyTuNhap(nhap, c, batTelex);
            tGo = 0;
            sf::String hien = laMatKhau && !hienMatKhau ? sf::String() : sfU8(nhap);
            float cx = oX + 16 + (laMatKhau && !hienMatKhau ? giaiMaUTF8(nhap).size() * 13.0f : doRong(g->fontNut, hien, 18));
            for (int i = 0; i < 3; i++)
            {
                HatNo h;
                float goc = ngauNhien(-PI, 0);
                h.x = min(cx, oX + oW - 50); h.y = oY + oH / 2;
                h.vx = cos(goc) * ngauNhien(35, 110); h.vy = sin(goc) * ngauNhien(35, 110);
                h.tuoiTho = h.song = ngauNhien(0.18f, 0.36f);
                h.r = ngauNhien(1.5f, 2.8f);
                h.mau = MAU_ACCENT;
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
            if (daGui || daHuy) continue;
            if (xuLySuKienThanhCuon(sk)) continue;
            if (sk.loai == SK_CHUOT_XUONG && sk.chuotTrai)
            {
                if (nutOk.chua(sk.x, sk.y)) dangNhan = true;
                else if (nutHuy.chua(sk.x, sk.y)) dangNhanHuy = true;
                else if (hoverMat) hienMatKhau = !hienMatKhau;
                else if (hoverXoa) { nhap.clear(); tGo = 0; banHat(sk.x, sk.y, MAU_DANGER, 10, 160); }
                else if (!laMatKhau && hoverTelex)
                {
                    batTelex = !batTelex;
                    banHat(sk.x, sk.y, batTelex ? MAU_SUCCESS : MAU_INFO, 12, 180);
                }
            }
            else if (sk.loai == SK_CHUOT_LEN && sk.chuotTrai)
            {
                if (dangNhan && nutOk.chua(sk.x, sk.y))
                {
                    daGui = true; nutOk.loe = 1.0f;
                    banHat(sk.x, sk.y, MAU_SUCCESS, 22, 280);
                }
                else if (dangNhanHuy && nutHuy.chua(sk.x, sk.y))
                {
                    daHuy = true; nutHuy.loe = 1.0f;
                    banHat(sk.x, sk.y, MAU_DANGER, 18, 240);
                }
                dangNhan = false;
                dangNhanHuy = false;
            }
            else if (sk.loai == SK_CUON)
                cuonNoiDung(sk.cuon, true);
            else if (sk.loai == SK_PHIM)
            {
                if (sk.phim == sf::Keyboard::Key::Enter)
                {
                    daGui = true; nutOk.loe = 1.0f;
                    banHat(nutOk.x + nutOk.w / 2, nutOk.y + nutOk.h / 2, MAU_SUCCESS, 22, 280);
                }
                else if (sk.phim == sf::Keyboard::Key::Backspace)
                {
                    if (sk.ctrl) nhap.clear();
                    else xoaKyTuCuoiUTF8(nhap);
                    tGo = 0;
                }
                else if (sk.phim == sf::Keyboard::Key::Escape)
                {
                    if (!nhap.empty()) { nhap.clear(); tGo = 0; }
                    else
                    {
                        daHuy = true; nutHuy.loe = 1.0f;
                        banHat(nutHuy.x + nutHuy.w / 2, nutHuy.y + nutHuy.h / 2, MAU_DANGER, 18, 240);
                    }
                }
                else if (sk.phim == sf::Keyboard::Key::Up) cuonNoiDung(72.0f);
                else if (sk.phim == sf::Keyboard::Key::Down) cuonNoiDung(-72.0f);
                else if (sk.phim == sf::Keyboard::Key::PageUp) cuonNoiDung(240.0f);
                else if (sk.phim == sf::Keyboard::Key::PageDown) cuonNoiDung(-240.0f);
                else if (sk.phim == sf::Keyboard::Key::Space && sk.ctrl && !laMatKhau) batTelex = !batTelex;
                else if (sk.phim == sf::Keyboard::Key::V && sk.ctrl)
                {
                    sf::String danU = sf::Clipboard::getString();
                    for (size_t i = 0; i < danU.getSize(); i++)
                        if (danU[i] >= 32 && danU[i] != 127) themUTF8(nhap, danU[i]);
                    tGo = 0;
                }
                else
                {
                    bool coKyTuKem = (idx + 1 < dsSuKien.size() && dsSuKien[idx + 1].loai == SK_KY_TU);
                    if (!coKyTuKem)
                    {
                        uint32_t ch = phimSangKyTu(sk);
                        if (ch != 0) hieuUngGo(ch);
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
        if (daHuy)
        {
            tGui += g->dt;
            if (tGui > 0.12f)
            {
                datConTro(0);
                throw LoiHuyNhap();
            }
        }
        else if (daGui)
        {
            tGui += g->dt;
            if (tGui > 0.14f)
            {
                cout << loiNhac << (laMatKhau ? string(giaiMaUTF8(nhap).size(), '*') : nhap) << "\n";
                datConTro(0);
                return nhap;
            }
        }
        datConTro(hoverOk || hoverHuy || hoverMat || hoverXoa || hoverTelex ? 1 : (hoverO ? 2 : 0));
        capNhatNut(nutOk, hoverOk, dangNhan && hoverOk);
        capNhatNut(nutHuy, hoverHuy, dangNhanHuy && hoverHuy);

        g->cuaSo->clear();
        veNen();
        veThanhTren();
        float vungH = yThanh - 16.0f - Y_NOI_DUNG;
        veKhungNoiDung(30.0f, Y_NOI_DUNG, RONG - 60.0f, vungH, MAU_BORDER);
        if (!daCuonXuongCuoi && g->caoNoiDung > vungH)
        {
            g->cuon = g->cuonDich = max(0.0f, g->caoNoiDung - vungH + 10.0f);
            daCuonXuongCuoi = true;
        }
        else if (!daCuonXuongCuoi && g->caoNoiDung > 0)
        {
            daCuonXuongCuoi = true;
        }

        // Card form nhập liệu hiện đại phía dưới (tự động hiện dòng cảnh báo đỏ/vàng ngay trên ô nhập nếu nhập sai)
        bool dangBaoSai = coCanhBaoNhap && nhap.empty();
        sf::Color mauNhanKhung = (g->lac > 0 || dangBaoSai) ? mauCanhBaoNhap : MAU_ACCENT;
        float rung = sin(g->lac * 70.0f) * g->lac * 18.0f;
        veTheKinh(30.0f + rung, yThanh, RONG - 60.0f, hThanh, 18, sf::Color(18, 23, 38, 244),
                  (g->lac > 0 || dangBaoSai) ? doTrong(mauCanhBaoNhap, 0.75f) : doTrong(MAU_ACCENT, 0.35f), 1.0f, true,
                  mauNhanKhung);

        veChu(g->fontNut, catChoVua(g->fontNut, nhacHien, 16, RONG - 320.0f, true),
              16, oX + rung, yThanh + 16, MAU_TEXT, true);

        if (coCanhBaoNhap)
        {
            veIcon(g->parsed.mucDoTB == 3 ? IC_TU_CHOI : IC_CANH_BAO, oX + 9.0f + rung, yThanh + 55.0f, 7.5f, mauCanhBaoNhap);
            sf::String sCb = catChoVua(g->fontNut, chuHienThi(g->parsed.canhBaoNhap, g->fontNut, true), 13, RONG - 150.0f, true);
            veChu(g->fontNut, sCb, 13, oX + 24.0f + rung, yThanh + 46.0f, mauCanhBaoNhap, true);
        }

        if (!laMatKhau)
        {
            sf::Color mc = batTelex ? MAU_SUCCESS : MAU_INFO;
            string nhanTl = batTelex ? "Bộ gõ: VN Telex" : "Bộ gõ: EN (Latin)";
            veHopBo(tlX + rung, tlY, tlW, tlH, 13, doTrong(mc, hoverTelex ? 0.28f : 0.16f), doTrong(mc, 0.65f), 1.1f);
            sf::String sTl = sfU8(nhanTl);
            float wTl = doRong(g->fontNut, sTl, 12, true);
            veChu(g->fontNut, sTl, 12, tlX + rung + (tlW - wTl) / 2, tlY + 5, mc, true);
        }

        float nhip = 0.5f + 0.5f * sin(g->t * 3.0f);
        sf::Color vienO = (g->lac > 0 || dangBaoSai) ? mauCanhBaoNhap : tronMau(MAU_ACCENT, MAU_INFO, nhip * 0.45f);
        veHopBo(oX - 3 + rung, oY - 3, oW + 6, oH + 6, 14, doTrong(vienO, 0.14f));
        veHopBo(oX + rung, oY, oW, oH, 12, sf::Color(10, 13, 22, 245), vienO, 1.6f);

        float chuX = oX + 16 + rung;
        float demPhai = (laMatKhau ? 40.0f : 0.0f) + (!nhap.empty() ? 32.0f : 0.0f);
        float rongToiDa = oW - 32 - demPhai;
        float cuoiChu = chuX;
        if (laMatKhau && !hienMatKhau)
        {
            size_t soKyTu = giaiMaUTF8(nhap).size();
            for (size_t i = 0; i < soKyTu && 13.0f * i < rongToiDa; i++)
                veTron(chuX + 6 + 13.0f * i, oY + oH / 2, 4.2f, MAU_TEXT);
            cuoiChu = chuX + 13.0f * min((float)soKyTu, rongToiDa / 13.0f);
        }
        else
        {
            sf::String s = chuHienThi(nhap, g->fontNut, false);
            while (s.getSize() > 0 && doRong(g->fontNut, s, 18) > rongToiDa)
                s.erase(0);
            cuoiChu = chuX + veChu(g->fontNut, s, 18, chuX, oY + oH / 2 - 12, MAU_TEXT);
            if (nhap.empty())
                veChu(g->fontNut, sfU8("Nhập tại đây rồi nhấn Enter (bấm Hủy hoặc Esc để quay lại)..."), 15,
                      chuX + 2, oY + oH / 2 - 10, doTrong(MAU_MUTED, 0.65f));
        }
        if (tGo < 0.5f || fmod(g->t, 1.0f) < 0.55f)
            veHopBo(cuoiChu + 2, oY + 12, 2.2f, oH - 24, 1, MAU_ACCENT);

        if (!nhap.empty())
        {
            float cx = xXoa + rung, cy = oY + oH / 2;
            sf::Color mx = hoverXoa ? MAU_DANGER : MAU_MUTED;
            veTron(cx, cy, 10, doTrong(mx, hoverXoa ? 0.25f : 0.1f), mx, 1.0f);
            veChuNhat(cx, cy, 9, 1.8f, hoverXoa ? sf::Color::White : mx, 45);
            veChuNhat(cx, cy, 9, 1.8f, hoverXoa ? sf::Color::White : mx, -45);
        }
        if (laMatKhau)
        {
            float ex = oX + oW - 24 + rung, ey = oY + oH / 2;
            sf::Color me = hoverMat ? MAU_ACCENT : MAU_MUTED;
            veTron(ex, ey, 8.5f, sf::Color::Transparent, me, 1.8f);
            veTron(ex, ey, 3.2f, me);
            if (!hienMatKhau) veChuNhat(ex, ey, 24, 2.2f, me, -40);
        }

        nutOk.x = oX + oW + 14.0f + rung;
        nutHuy.x = nutOk.x + wOk + gapNut;
        veNut(nutOk, false, 1.0f, 0.0f);
        veNut(nutHuy, false, 1.0f, 0.0f);
        ketThucKhung();
        if (!daGui && !daHuy)
            nghiNeuNhanRoi();
    }
}

void dungManHinh(const string &thongBao)
{
    khoiTao();
    dungLaiNoiDung();
    bool coLoi = (g->parsed.mucDoTB == 3);
    bool coCanhBao = (g->parsed.mucDoTB == 2);

    string td = doanTieuDeTho(g->boDem.noiDung);
    batDauManHinh(coLoi ? (td.empty() ? "Có lỗi xảy ra" : td) : (td.empty() ? "Thông báo" : td));
    if (coLoi) g->lac = 0.35f;
    else if (coCanhBao) g->lac = 0.22f;

    Nut nut;
    chuanBiNut(nut, coLoi ? "Đã hiểu" : "Tiếp tục");
    nut.loai = coLoi ? NUT_NGUY_HIEM : NUT_DONG_Y;
    nut.icon = coLoi ? IC_TU_CHOI : IC_XAC_NHAN;
    nut.w = 260; nut.h = 50;
    nut.x = (RONG - nut.w) / 2;
    nut.y = CAO - nut.h - 28;

    string goiY = catKhoangTrang(thongBao);
    if (goiY.empty() || coChua(goiY, "ENTER")) goiY = "Bấm nút hoặc nhấn Enter để tiếp tục";
    sf::String goiYHien = chuHienThi(goiY, g->fontNut, true);

    bool dangNhan = false, daBam = false, daCuonToiCanhBao = false;
    float tBam = 0;
    while (true)
    {
        bool hover = !daBam && nut.chua(g->chuotX, g->chuotY);
        SuKien sk;
        while (laySuKien(*g->cuaSo, sk))
        {
            xuLySuKienChung(sk);
            if (daBam) continue;
            if (xuLySuKienThanhCuon(sk)) continue;
            if (sk.loai == SK_CHUOT_XUONG && sk.chuotTrai && nut.chua(sk.x, sk.y)) dangNhan = true;
            else if (sk.loai == SK_CHUOT_LEN && sk.chuotTrai)
            {
                if (dangNhan && nut.chua(sk.x, sk.y))
                {
                    daBam = true; nut.loe = 1.0f;
                    banHat(sk.x, sk.y, coLoi ? MAU_DANGER : MAU_SUCCESS, 24, 300);
                }
                dangNhan = false;
            }
            else if (sk.loai == SK_CUON) cuonNoiDung(sk.cuon, true);
            else if (sk.loai == SK_PHIM)
            {
                if (sk.phim == sf::Keyboard::Key::Enter || sk.phim == sf::Keyboard::Key::Space)
                {
                    daBam = true; nut.loe = 1.0f;
                    banHat(nut.x + nut.w / 2, nut.y + nut.h / 2, coLoi ? MAU_DANGER : MAU_SUCCESS, 24, 300);
                }
                else if (sk.phim == sf::Keyboard::Key::Up) cuonNoiDung(72.0f);
                else if (sk.phim == sf::Keyboard::Key::Down) cuonNoiDung(-72.0f);
                else if (sk.phim == sf::Keyboard::Key::PageUp) cuonNoiDung(240.0f);
                else if (sk.phim == sf::Keyboard::Key::PageDown) cuonNoiDung(-240.0f);
                else if (sk.phim == sf::Keyboard::Key::Home) g->cuonDich = 0.0f;
                else if (sk.phim == sf::Keyboard::Key::End && g->caoNoiDung > 0)
                    g->cuonDich = max(0.0f, g->caoNoiDung - (nut.y - 42.0f - Y_NOI_DUNG) + 10.0f);
            }
        }
        capNhatThoiGian();
        if (daBam)
        {
            tBam += g->dt;
            if (tBam > 0.2f) { datConTro(0); return; }
        }
        datConTro(hover ? 1 : 0);
        capNhatNut(nut, hover, dangNhan && hover);

        g->cuaSo->clear();
        veNen();
        veThanhTren();
        float vungH = nut.y - 42.0f - Y_NOI_DUNG;
        veKhungNoiDung(30.0f, Y_NOI_DUNG, RONG - 60.0f, vungH,
                       coLoi ? doTrong(MAU_DANGER, 0.5f) : (coCanhBao ? doTrong(MAU_WARNING, 0.45f) : MAU_BORDER));
        if (!daCuonToiCanhBao && g->caoNoiDung > 0.0f)
        {
            if (!g->parsed.dsThongDiep.empty() && g->caoNoiDung > vungH)
                g->cuon = g->cuonDich = max(0.0f, g->caoNoiDung - vungH + 10.0f);
            daCuonToiCanhBao = true;
        }
        float wg = doRong(g->fontNut, goiYHien, 13);
        veChu(g->fontNut, goiYHien, 13, (RONG - wg) / 2, nut.y - 26, MAU_MUTED);
        veNut(nut, true, 1.0f, 0.08f);
        ketThucKhung();
        if (!daBam)
            nghiNeuNhanRoi();
    }
}

} // namespace GiaoDien

#endif // CHE_DO_CONSOLE
