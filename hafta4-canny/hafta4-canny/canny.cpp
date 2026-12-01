#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <limits>
#include <queue>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace std;

using Goruntu = vector<vector<double>>;

string sonrakiDeger(istream& dosya) {
    string deger;
    while (dosya >> deger) {
        if (deger[0] == '#') {
            dosya.ignore(numeric_limits<streamsize>::max(), '\n');
        } else {
            return deger;
        }
    }
    throw runtime_error("Dosyada eksik veri var.");
}

Goruntu pgmOku(const string& yol) {
    ifstream dosya(yol);
    if (!dosya) throw runtime_error("Giris dosyasi acilamadi.");
    if (sonrakiDeger(dosya) != "P2") {
        throw runtime_error("Goruntu metin biciminde P2 PGM olmali.");
    }
    int genislik = stoi(sonrakiDeger(dosya));
    int yukseklik = stoi(sonrakiDeger(dosya));
    int enBuyuk = stoi(sonrakiDeger(dosya));
    if (genislik < 3 || yukseklik < 3 || enBuyuk < 1 || enBuyuk > 65535) {
        throw runtime_error("Gecersiz goruntu boyutu veya piksel araligi.");
    }
    Goruntu goruntu(yukseklik, vector<double>(genislik));
    for (auto& satir : goruntu) {
        for (double& piksel : satir) {
            int deger = stoi(sonrakiDeger(dosya));
            if (deger < 0 || deger > enBuyuk) {
                throw runtime_error("Piksel degeri aralik disinda.");
            }
            piksel = deger * 255.0 / enBuyuk;
        }
    }
    return goruntu;
}

void pgmYaz(const string& yol, const Goruntu& goruntu) {
    ofstream dosya(yol);
    if (!dosya) throw runtime_error("Cikis dosyasi acilamadi.");
    dosya << "P2\n" << goruntu[0].size() << ' ' << goruntu.size() << "\n255\n";
    for (const auto& satir : goruntu) {
        for (double piksel : satir) {
            dosya << clamp(static_cast<int>(round(piksel)), 0, 255) << ' ';
        }
        dosya << '\n';
    }
    if (!dosya) throw runtime_error("Goruntu yazilamadi.");
}

Goruntu gaussFiltre(const Goruntu& giris) {
    const double sigma = 1.4;
    double filtre[5][5];
    double toplam = 0;
    for (int y = -2; y <= 2; y++) {
        for (int x = -2; x <= 2; x++) {
            filtre[y + 2][x + 2] = exp(-(x * x + y * y) / (2 * sigma * sigma));
            toplam += filtre[y + 2][x + 2];
        }
    }
    int h = static_cast<int>(giris.size());
    int w = static_cast<int>(giris[0].size());
    Goruntu sonuc(h, vector<double>(w, 0));
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            for (int dy = -2; dy <= 2; dy++) {
                for (int dx = -2; dx <= 2; dx++) {
                    int yy = clamp(y + dy, 0, h - 1);
                    int xx = clamp(x + dx, 0, w - 1);
                    sonuc[y][x] += giris[yy][xx] * filtre[dy + 2][dx + 2] / toplam;
                }
            }
        }
    }
    return sonuc;
}

void sobelFiltre(const Goruntu& giris, Goruntu& buyukluk, Goruntu& yon) {
    const int sx[3][3] = {{-1, 0, 1}, {-2, 0, 2}, {-1, 0, 1}};
    const int sy[3][3] = {{-1, -2, -1}, {0, 0, 0}, {1, 2, 1}};
    const double pi = acos(-1.0);
    int h = static_cast<int>(giris.size());
    int w = static_cast<int>(giris[0].size());
    buyukluk.assign(h, vector<double>(w, 0));
    yon.assign(h, vector<double>(w, 0));
    for (int y = 1; y < h - 1; y++) {
        for (int x = 1; x < w - 1; x++) {
            double gx = 0, gy = 0;
            for (int dy = -1; dy <= 1; dy++) {
                for (int dx = -1; dx <= 1; dx++) {
                    gx += giris[y + dy][x + dx] * sx[dy + 1][dx + 1];
                    gy += giris[y + dy][x + dx] * sy[dy + 1][dx + 1];
                }
            }
            buyukluk[y][x] = hypot(gx, gy);
            yon[y][x] = atan2(gy, gx) * 180.0 / pi;
            if (yon[y][x] < 0) yon[y][x] += 180.0;
        }
    }
}

Goruntu nonMaximumSuppression(const Goruntu& buyukluk, const Goruntu& yon) {
    int h = static_cast<int>(buyukluk.size());
    int w = static_cast<int>(buyukluk[0].size());
    Goruntu sonuc(h, vector<double>(w, 0));
    for (int y = 1; y < h - 1; y++) {
        for (int x = 1; x < w - 1; x++) {
            double aci = yon[y][x];
            double a, b;
            if (aci < 22.5 || aci >= 157.5) {
                a = buyukluk[y][x - 1];
                b = buyukluk[y][x + 1];
            } else if (aci < 67.5) {
                a = buyukluk[y - 1][x - 1];
                b = buyukluk[y + 1][x + 1];
            } else if (aci < 112.5) {
                a = buyukluk[y - 1][x];
                b = buyukluk[y + 1][x];
            } else {
                a = buyukluk[y - 1][x + 1];
                b = buyukluk[y + 1][x - 1];
            }
            if (buyukluk[y][x] >= a && buyukluk[y][x] >= b) {
                sonuc[y][x] = buyukluk[y][x];
            }
        }
    }
    return sonuc;
}

Goruntu hysteresisThresholding(const Goruntu& giris, double altEsik, double ustEsik) {
    int h = static_cast<int>(giris.size());
    int w = static_cast<int>(giris[0].size());
    Goruntu sonuc(h, vector<double>(w, 0));
    queue<pair<int, int>> kuyruk;
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            if (giris[y][x] >= ustEsik) {
                sonuc[y][x] = 255;
                kuyruk.push({y, x});
            }
        }
    }
    while (!kuyruk.empty()) {
        auto [y, x] = kuyruk.front();
        kuyruk.pop();
        for (int dy = -1; dy <= 1; dy++) {
            for (int dx = -1; dx <= 1; dx++) {
                int yy = y + dy, xx = x + dx;
                if (yy < 0 || yy >= h || xx < 0 || xx >= w) continue;
                if (sonuc[yy][xx] == 0 && giris[yy][xx] >= altEsik) {
                    sonuc[yy][xx] = 255;
                    kuyruk.push({yy, xx});
                }
            }
        }
    }
    return sonuc;
}

int main(int argc, char* argv[]) {
    if (argc != 3 && argc != 5) {
        cerr << "Kullanim: canny giris.pgm sonuc.pgm [altEsik ustEsik]\n";
        return 1;
    }
    try {
        double altEsik = argc == 5 ? stod(argv[3]) : 40.0;
        double ustEsik = argc == 5 ? stod(argv[4]) : 100.0;
        if (!isfinite(altEsik) || !isfinite(ustEsik) || altEsik <= 0 || ustEsik <= altEsik) {
            throw runtime_error("Esikler 0 < altEsik < ustEsik kosulunu saglamali.");
        }
        Goruntu giris = pgmOku(argv[1]);
        Goruntu yumusatilmis = gaussFiltre(giris);
        Goruntu buyukluk, yon;
        sobelFiltre(yumusatilmis, buyukluk, yon);
        Goruntu inceltilmis = nonMaximumSuppression(buyukluk, yon);
        Goruntu sonuc = hysteresisThresholding(inceltilmis, altEsik, ustEsik);
        pgmYaz(argv[2], sonuc);
        cout << "Kenar goruntusu kaydedildi.\n";
    } catch (const exception& hata) {
        cerr << hata.what() << '\n';
        return 1;
    }
    return 0;
}
