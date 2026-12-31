#pragma once

#include <array>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <string_view>

namespace tacz::android {

// Asignación de teclado y mouse.
// Código > 0: tecla (keycode de Android). Código < 0: botón del mouse. 0: sin asignar.
class KeyBinds {
public:
    static constexpr int kCount = 9;  // 0..7 igual que los botones táctiles, 8 = descargar

    static KeyBinds& get() { static KeyBinds k; return k; }

    static const char* id(int i) {
        static constexpr const char* v[kCount] = {"bind_fire", "bind_aim", "bind_reload", "bind_mode",
            "bind_inspect", "bind_refit", "bind_melee", "bind_crawl", "bind_unload"};
        return v[i];
    }
    static const char* title(int i) {
        static constexpr const char* v[kCount] = {"Disparar", "Apuntar", "Recargar", "Modo de disparo / zoom",
            "Inspeccionar", "Accesorios", "Golpe", "Acostarse", "Descargar arma"};
        return v[i];
    }
    static int indexOf(std::string_view key) {
        for (int i = 0; i < kCount; ++i) if (key == id(i)) return i;
        return -1;
    }

    void load(const std::filesystem::path& path) {
        std::lock_guard lock(mutex_);
        path_ = path;
        std::ifstream in(path_);
        std::string name;
        int code = 0;
        while (in >> name >> code)
            if (const int i = indexOf(name); i >= 0) codes_[i] = code;
    }
    void startCapture(int i) { std::lock_guard lock(mutex_); waiting_ = i; }

    // Devuelve true si la pulsación se usó para asignar. Esc cancela, Supr borra.
    bool capture(int code) {
        std::lock_guard lock(mutex_);
        if (waiting_ < 0) return false;
        if (code != 111 && code != 4) {
            if (code == 112) codes_[waiting_] = 0;
            else {
                for (int& c : codes_) if (c == code) c = 0;  // evita duplicados
                codes_[waiting_] = code;
            }
            save();
        }
        waiting_ = -1;
        return true;
    }
    int actionFor(int code) const {
        std::lock_guard lock(mutex_);
        for (int i = 0; i < kCount; ++i) if (code != 0 && codes_[i] == code) return i;
        return -1;
    }
    std::string label(int i) const {
        std::lock_guard lock(mutex_);
        const int c = codes_[i];
        std::string key;
        if (waiting_ == i) key = "pulsa una tecla...";
        else if (c == 0) key = "sin asignar";
        else if (c == -1) key = "Clic izquierdo";
        else if (c == -2) key = "Clic derecho";
        else if (c < 0) key = "Mouse " + std::to_string(-c);
        else if (c >= 29 && c <= 54) key = std::string(1, static_cast<char>('A' + c - 29));
        else if (c >= 7 && c <= 16) key = std::string(1, static_cast<char>('0' + c - 7));
        else if (c == 62) key = "Espacio";
        else if (c == 59 || c == 60) key = "Shift";
        else if (c == 113 || c == 114) key = "Ctrl";
        else key = "Tecla " + std::to_string(c);
        return std::string(title(i)) + ": " + key;
    }

private:
    void save() const {
        std::ofstream out(path_, std::ios::trunc);
        for (int i = 0; i < kCount; ++i) out << id(i) << ' ' << codes_[i] << '\n';
    }
    mutable std::mutex mutex_;
    std::filesystem::path path_;
    // Clic izq, clic der, R, G, H, Z, V, C, U
    std::array<int, kCount> codes_{-1, -2, 46, 35, 36, 54, 50, 31, 49};
    int waiting_ = -1;
};

}
