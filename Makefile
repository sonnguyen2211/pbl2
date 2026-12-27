# ============================================================
# MAKEFILE ĐA NỀN TẢNG (macOS / Windows MinGW / Linux)
#
# Trên macOS / Linux:
#   make          -> Biên dịch bản đồ họa SFML
#   make run      -> Biên dịch và chạy ngay
#   make console  -> Biên dịch bản console cũ
#   make clean    -> Xóa file tạm
#
# Trên Windows (CMD / PowerShell / MSYS2):
#   mingw32-make  (hoặc chạy trực tiếp file build_win.bat)
# ============================================================

CXXFLAGS := -std=c++17 -O2 -Wall -Wextra
SRCS     := $(wildcard *.cpp)
HDRS     := $(wildcard *.h)

ifeq ($(OS),Windows_NT)
    # ---------------- WINDOWS (CMD / PowerShell / MSYS2) ----------------
    CXX         := g++
    TARGET      := quanlycuahang.exe
    CONSOLE_BIN := quanlycuahang_console.exe
    RUN_CMD     := $(TARGET)

    ifneq ($(wildcard sfml/lib-win64/libsfml-graphics-s.a),)
        SFML_CFLAGS := -DSFML_STATIC -DWIN32_LEAN_AND_MEAN -DNOMINMAX -Isfml/include
        SFML_LIBS   := -Wl,--start-group \
                       sfml/lib-win64/libsfml-graphics-s.a \
                       sfml/lib-win64/libsfml-window-s.a \
                       sfml/lib-win64/libsfml-system-s.a \
                       sfml/lib-win64/libfreetype.a \
                       sfml/lib-win64/libharfbuzz.a \
                       -Wl,--end-group \
                       -lopengl32 -lgdi32 -lwinmm -luser32 -ladvapi32
    else
        SFML_CFLAGS :=
        SFML_LIBS   := -lsfml-graphics -lsfml-window -lsfml-system
    endif
else
    # ---------------- macOS / Linux ----------------
    UNAME_S     := $(shell uname -s)
    TARGET      := quanlycuahang
    CONSOLE_BIN := quanlycuahang_console
    RUN_CMD     := ./$(TARGET)

    ifeq ($(UNAME_S),Darwin)
        CXX := clang++
        ifneq ($(wildcard sfml/include/SFML/Graphics.hpp),)
            SFML_CFLAGS := -DSFML_STATIC -Isfml/include
            SFML_LIBS   := sfml/lib/libsfml-graphics-s.a sfml/lib/libsfml-window-s.a sfml/lib/libsfml-system-s.a \
                           sfml/lib/libfreetype.a sfml/lib/libharfbuzz.a \
                           -Wl,-ObjC -framework Foundation -framework AppKit -framework IOKit \
                           -framework Carbon -framework OpenGL -framework CoreVideo
        else ifneq ($(wildcard /opt/homebrew/include/SFML/Graphics.hpp),)
            SFML_CFLAGS := -I/opt/homebrew/include
            SFML_LIBS   := -L/opt/homebrew/lib -lsfml-graphics -lsfml-window -lsfml-system -Wl,-rpath,/opt/homebrew/lib
        else
            SFML_CFLAGS := -I/usr/local/include
            SFML_LIBS   := -L/usr/local/lib -lsfml-graphics -lsfml-window -lsfml-system -Wl,-rpath,/usr/local/lib
        endif
    else
        CXX         := g++
        SFML_CFLAGS :=
        SFML_LIBS   := -lsfml-graphics -lsfml-window -lsfml-system
    endif
endif

.PHONY: all sys run console clean

all: $(TARGET)

$(TARGET): $(SRCS) $(HDRS)
	$(CXX) $(CXXFLAGS) $(SFML_CFLAGS) $(SRCS) -o $(TARGET) $(SFML_LIBS)

# Dùng khi máy Windows cài SFML hệ thống (MSYS2 pacman) khác phiên bản GCC với sfml/lib-win64
sys:
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET) -lsfml-graphics -lsfml-window -lsfml-system

run: $(TARGET)
	$(RUN_CMD)

console:
	$(CXX) $(CXXFLAGS) -DCHE_DO_CONSOLE $(SRCS) -o $(CONSOLE_BIN)

clean:
ifeq ($(OS),Windows_NT)
	-del /Q $(TARGET) $(CONSOLE_BIN) 2>nul
else
	rm -rf .build $(CONSOLE_BIN)
endif
