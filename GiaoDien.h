#ifndef GIAODIEN_H
#define GIAODIEN_H

// ============================================================
// GIAO DIỆN ĐỒ HỌA SFML (<SFML/Graphics.hpp>)
//
// Ý tưởng: toàn bộ chương trình vẫn dùng các hàm trong Utils (chonMenuMuiTen,
// nhapDong, dungManHinh, xoaManHinh...). Khi biên dịch ở chế độ đồ họa
// (mặc định), các hàm đó chuyển sang gọi module này:
//   - Menu           -> các NÚT bấm bằng chuột (hover sáng lên, nhấn lún xuống,
//                       click bắn hạt + vòng sóng lan ra). Vẫn dùng được ↑/↓/Enter/số.
//   - Nhập liệu      -> ô nhập chữ có con trỏ nhấp nháy, nút "Xác nhận".
//   - Dừng màn hình  -> nút "Tiếp tục".
//   - cout           -> được "bắt" lại và vẽ vào khung nội dung (cuộn bằng chuột).
// Nền có gradient chuyển màu + bong bóng bay + quầng sáng theo chuột.
//
// Muốn chạy lại bản console cũ: biên dịch với cờ -DCHE_DO_CONSOLE
// ============================================================

#include <string>
#include <vector>
using namespace std;

namespace GiaoDien
{
    void khoiDong();  // mở cửa sổ, chuyển hướng cout vào khung nội dung
    void ketThuc();   // hiệu ứng mờ dần rồi đóng cửa sổ, trả cout về như cũ

    void xoaNoiDung(); // tương đương xoaManHinh()

    // Hiện các nút bấm; trả về vị trí nút được chọn, -1 nếu ESC (khi choPhepEsc)
    int chonMenu(const string &tieuDe, const vector<string> &cacLuaChon,
                 int viTriBatDau, bool choPhepEsc, const string &noiDungPhu);

    // Ô nhập 1 dòng chữ (hỗ trợ tiếng Việt, Ctrl/Cmd+V để dán)
    string nhapDong(const string &loiNhac);

    // Chờ người dùng bấm nút "Tiếp tục" (hoặc Enter)
    void dungManHinh(const string &thongBao);
}

#endif
