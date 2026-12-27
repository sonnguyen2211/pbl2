# ============================================================
# MAKEFILE - HỆ THỐNG QUẢN LÝ NHÀ HÀNG (ĐỒ HỌA SFML & CONSOLE)
#
# Cách dùng:
#   make          -> Biên dịch bản đồ họa SFML (nút bấm click chuột + hiệu ứng)
#   make run      -> Biên dịch và chạy ngay
#   make console  -> Biên dịch bản console cũ (không cần SFML)
#   make clean    -> Xóa file biên dịch tạm
# ============================================================

UNAME_S  := $(shell uname -s 2>/dev/null || echo Windows)
ifeq ($(UNAME_S),Darwin)
    CXX := clang++
else
    CXX := g++
endif

CXXFLAGS := -std=c++17 -O2 -Wall -Wextra
TARGET   := quanlycuahang
SRCS     := $(wildcard *.cpp)
OBJDIR   := .build
OBJS     := $(patsubst %.cpp,$(OBJDIR)/%.o,$(SRCS))

# Trên macOS: ưu tiên thư viện SFML tĩnh đi kèm trong ./sfml (nếu có), sau đó tới Homebrew.
# Trên Windows (MSYS2/MinGW) và Linux: dùng g++ và thư viện SFML cài trên hệ thống.
ifeq ($(UNAME_S),Darwin)
    ifneq ($(wildcard sfml/include/SFML/Graphics.hpp),)
        SFML_CFLAGS := -DSFML_STATIC -Isfml/include
        SFML_LIBS   := sfml/lib/libsfml-graphics-s.a sfml/lib/libsfml-window-s.a sfml/lib/libsfml-system-s.a \
                       sfml/lib/libfreetype.a sfml/lib/libharfbuzz.a \
                       -Wl,-ObjC -framework Foundation -framework AppKit -framework IOKit \
                       -framework Carbon -framework OpenGL -framework CoreVideo
    else ifneq ($(wildcard /opt/homebrew/include/SFML/Graphics.hpp),)
        SFML_CFLAGS := -I/opt/homebrew/include
        SFML_LIBS   := -L/opt/homebrew/lib -lsfml-graphics -lsfml-window -lsfml-system -Wl,-rpath,/opt/homebrew/lib
    else ifneq ($(wildcard /usr/local/include/SFML/Graphics.hpp),)
        SFML_CFLAGS := -I/usr/local/include
        SFML_LIBS   := -L/usr/local/lib -lsfml-graphics -lsfml-window -lsfml-system -Wl,-rpath,/usr/local/lib
    else
        SFML_CFLAGS :=
        SFML_LIBS   := -lsfml-graphics -lsfml-window -lsfml-system
    endif
else
    SFML_CFLAGS :=
    SFML_LIBS   := -lsfml-graphics -lsfml-window -lsfml-system
endif

.PHONY: all run console clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(TARGET) $(SFML_LIBS)

$(OBJDIR)/%.o: %.cpp GiaoDien.h Utils.h
	@mkdir -p $(OBJDIR)
	$(CXX) $(CXXFLAGS) $(SFML_CFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

console:
	$(CXX) $(CXXFLAGS) -DCHE_DO_CONSOLE $(SRCS) -o $(TARGET)_console

clean:
	rm -rf $(OBJDIR)
