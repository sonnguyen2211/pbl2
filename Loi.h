#ifndef LOI_H
#define LOI_H

#include <stdexcept>
#include <string>
using namespace std;

// ============================================================
// CÂY NGOẠI LỆ TỰ ĐỊNH NGHĨA (áp dụng KẾ THỪA cho ngoại lệ)
//
//   runtime_error (của C++)
//     └── LoiHeThong          : lỗi chung của chương trình
//           ├── LoiNhap       : luồng nhập đã đóng -> không cứu được, thoát chương trình
//           ├── LoiHuyNhap    : người dùng bấm nút Hủy khi nhập liệu -> quay lại màn hình trước
//           └── LoiNghiepVu   : lỗi có thể xử lý, báo người dùng rồi chạy tiếp
//                 ├── LoiFile
//                 ├── LoiDuLieu
//                 └── LoiHetHang
// ============================================================
class LoiHeThong : public runtime_error
{
public:
    explicit LoiHeThong(const string &noiDung) : runtime_error(noiDung) {}
};

class LoiNhap : public LoiHeThong
{
public:
    explicit LoiNhap(const string &noiDung) : LoiHeThong(noiDung) {}
};

// Người dùng chủ động bấm nút Hủy trên khung nhập liệu để quay lại màn hình trước
class LoiHuyNhap : public LoiHeThong
{
public:
    LoiHuyNhap() : LoiHeThong("Đã hủy nhập liệu") {}
};

class LoiNghiepVu : public LoiHeThong
{
public:
    explicit LoiNghiepVu(const string &noiDung) : LoiHeThong(noiDung) {}
};

// Không mở / không ghi được file
class LoiFile : public LoiNghiepVu
{
public:
    explicit LoiFile(const string &duongDan)
        : LoiNghiepVu("Không thể mở hoặc ghi file: " + duongDan) {}
};

// Một dòng dữ liệu trong file bị sai định dạng
class LoiDuLieu : public LoiNghiepVu
{
public:
    explicit LoiDuLieu(const string &noiDung)
        : LoiNghiepVu("Dữ liệu không hợp lệ: " + noiDung) {}
};

// Không đủ số lượng trong kho để bán
class LoiHetHang : public LoiNghiepVu
{
public:
    explicit LoiHetHang(const string &tenMon, int conLai)
        : LoiNghiepVu("Món \"" + tenMon + "\" chỉ còn " + to_string(conLai) + " phần trong kho") {}
};

#endif
