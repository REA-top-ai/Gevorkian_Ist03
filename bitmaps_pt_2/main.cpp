#include "bitmaps.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace std;
namespace fs = std::filesystem;

// 1. Хранение пикселей

Bitmap::Bitmap(int w, int h) {
    if (w <= 0 || h <= 0 || size_t(w) > pixels.max_size() / h) {
        throw invalid_argument("Недопустимый размер кадра");
    }
    width = w;
    height = h;
    pixels.resize(size_t(width) * height);
}

size_t Bitmap::Index(int x, int y) const {
    if (x < 0 || x >= width || y < 0 || y >= height) {
        throw out_of_range("Пиксель за границами кадра");
    }
    // Пропускаем y полных строк и ещё x пикселей в текущей строке.
    return size_t(y) * width + x;
}

Pixel Bitmap::GetPixel(int x, int y) const {
    return pixels[Index(x, y)];
}

void Bitmap::SetPixel(int x, int y, Pixel p) {
    pixels[Index(x, y)] = Pixel(p.R, p.G, p.B);
}

// 2. Гистограммы и экспозиция

// Ищем значение пикселя по его месту в отсортированном ряду.
// Нумерация мест начинается с 1. Сортировать сами пиксели не нужно.
int valueAt(const Channel& channel, long long position) {
    long long count = 0;
    for (int i = 0; i < 256; i++) {
        count += channel.histogram[i];
        if (count >= position) {
            return i;
        }
    }
    throw out_of_range("В гистограмме недостаточно пикселей");
}

double findMedian(const Channel& channel, long long n) {
    // Для 5 пикселей берём 3-й дважды, для 6 пикселей берём 3-й и 4-й.
    int left = valueAt(channel, (n + 1) / 2);
    int right = valueAt(channel, n / 2 + 1);
    return (left + right) / 2.0;
}

Statistics Bitmap::Histograms() const {
    Statistics stats;
    double sumY = 0, sumR = 0, sumG = 0, sumB = 0;
    long long n = pixels.size();

    for (Pixel p : pixels) {
        // Для гистограммы округляем Y, для среднего сохраняем дробную часть.
        int brightness = round(p.Y);
        stats.Y.histogram[brightness]++;
        stats.R.histogram[p.R]++;
        stats.G.histogram[p.G]++;
        stats.B.histogram[p.B]++;

        sumY += p.Y;
        sumR += p.R;
        sumG += p.G;
        sumB += p.B;
    }

    stats.Y.mean = sumY / n;
    stats.R.mean = sumR / n;
    stats.G.mean = sumG / n;
    stats.B.mean = sumB / n;

    stats.Y.median = findMedian(stats.Y, n);
    stats.R.median = findMedian(stats.R, n);
    stats.G.median = findMedian(stats.G, n);
    stats.B.median = findMedian(stats.B, n);
    return stats;
}

Channel Bitmap::Exposure() const {
    return Histograms().Y;
}

// 3. Баланс белого

Balance Bitmap::WhiteBalance(const Statistics& stats) const {
    Balance gains;
    gains.target = max({stats.R.mean, stats.G.mean, stats.B.mean});

    // Если весь канал чёрный, оставляем коэффициент 1, чтобы не делить на 0.
    if (stats.R.mean > 0) gains.Kr = gains.target / stats.R.mean;
    if (stats.G.mean > 0) gains.Kg = gains.target / stats.G.mean;
    if (stats.B.mean > 0) gains.Kb = gains.target / stats.B.mean;
    return gains;
}

int limitColor(double value) {
    if (value > 255) return 255;
    if (value < 0) return 0;
    return round(value);
}

Bitmap Bitmap::CorrectWhiteBalance(const Balance& gains) const {
    Bitmap result(width, height);
    for (size_t i = 0; i < pixels.size(); i++) {
        Pixel p = pixels[i];
        int red = limitColor(p.R * gains.Kr);
        int green = limitColor(p.G * gains.Kg);
        int blue = limitColor(p.B * gains.Kb);
        result.pixels[i] = Pixel(red, green, blue);
    }
    return result;
}

// 4. Карта фокуса. Резкие границы будут светлыми.
Bitmap Bitmap::FocusMap() const {
    Bitmap result(width, height);
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            // На краю кадра вместо отсутствующего соседа берём сам пиксель.
            double left = GetPixel(max(x - 1, 0), y).Y;
            double right = GetPixel(min(x + 1, width - 1), y).Y;
            double top = GetPixel(x, max(y - 1, 0)).Y;
            double bottom = GetPixel(x, min(y + 1, height - 1)).Y;
            double center = GetPixel(x, y).Y;

            double difference = abs(left + right + top + bottom - 4 * center);
            int gray = limitColor(difference * 3);
            result.SetPixel(x, y, Pixel(gray, gray, gray));
        }
    }
    return result;
}

// 5. Карта экспозиции. Цвет зависит от яркости исходного пикселя.
Bitmap Bitmap::FalseColor() const {
    Bitmap result(width, height);
    for (size_t i = 0; i < pixels.size(); i++) {
        int y = round(pixels[i].Y);
        Pixel color(y, y, y);

        if (y <= 5) {
            color = Pixel(111, 22, 187);  // почти чёрный
        } else if (y <= 30) {
            color = Pixel(30, 90, 255);   // тени
        } else if (y >= 250) {
            color = Pixel(245, 30, 30);   // почти белый
        } else if (y >= 225) {
            color = Pixel(255, 215, 0);   // светлые области
        } else if (y >= 115 && y <= 140) {
            color = Pixel(40, 195, 95);   // средние тона
        }
        result.pixels[i] = color;
    }
    return result;
}

// Вывод результатов

void printChannel(ostream& out, char name, const Channel& channel) {
    out << name << setw(15) << channel.mean << setw(11) << channel.median << '\n';
}

void report(const Statistics& stats, const fs::path& path, ostream& out) {
    out << "Канал    Среднее    Медиана\n";
    printChannel(out, 'Y', stats.Y);
    printChannel(out, 'R', stats.R);
    printChannel(out, 'G', stats.G);
    printChannel(out, 'B', stats.B);

    ofstream csv(path);
    csv.exceptions(ios::failbit | ios::badbit);
    csv << "value,Y,R,G,B\n";
    for (int i = 0; i < 256; i++) {
        csv << i << ',' << stats.Y.histogram[i] << ',' << stats.R.histogram[i]
            << ',' << stats.G.histogram[i] << ',' << stats.B.histogram[i] << '\n';
    }
    csv.close();
}

Bitmap loadBMP(const fs::path& path);
void saveBMP(const Bitmap& image, const fs::path& path);

int main(int argc, char* argv[]) {
    try {
        fs::path input = fs::path(argv[0]).parent_path() / "demo.bmp";
        fs::path folder = "results";
        if (argc > 1) input = argv[1];
        if (argc > 2) folder = argv[2];
        if (argc > 3) throw runtime_error("Запуск: bitmaps [файл.bmp] [папка]");

        Bitmap image = loadBMP(input);
        fs::create_directories(folder);
        for (string name : {"balanced.bmp", "focus.bmp", "false_color.bmp",
                            "before.csv", "after.csv", "report.txt"}) {
            if (fs::exists(folder / name) && fs::equivalent(input, folder / name)) {
                throw runtime_error("Выберите другую папку, чтобы сохранить оригинал");
            }
        }

        // Сначала анализируем исходный кадр, затем исправляем цвета.
        Statistics before = image.Histograms();
        Balance gains = image.WhiteBalance(before);
        Bitmap corrected = image.CorrectWhiteBalance(gains);
        Statistics after = corrected.Histograms();

        saveBMP(corrected, folder / "balanced.bmp");
        saveBMP(image.FocusMap(), folder / "focus.bmp");
        saveBMP(image.FalseColor(), folder / "false_color.bmp");

        // Собираем один и тот же отчёт для экрана и файла.
        ostringstream text;
        text << fixed << setprecision(3);
        text << image.Width() << " × " << image.Height() << '\n';
        text << "Исходный кадр (Y — экспозиция)\n";
        report(before, folder / "before.csv", text);
        text << "\nTarget = " << gains.target << "\nKr = " << gains.Kr
             << "  Kg = " << gains.Kg << "  Kb = " << gains.Kb << '\n';
        text << "\nПосле коррекции баланса белого\n";
        report(after, folder / "after.csv", text);

        ofstream file(folder / "report.txt");
        file.exceptions(ios::failbit | ios::badbit);
        file << text.str();
        file.close();
        cout << text.str() << "\nРезультаты в " << fs::absolute(folder) << '\n';
    } catch (const exception& error) {
        cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
    return 0;
}

// Чтение и запись BMP. В файле сначала идёт младший байт числа.
unsigned readNumber(istream& file, int bytes) {
    unsigned number = 0;
    unsigned place = 1;
    for (int i = 0; i < bytes; i++) {
        int byte = file.get();
        if (byte == EOF) throw runtime_error("Обрыв файла BMP");
        number += byte * place;
        place *= 256;
    }
    return number;
}

Bitmap loadBMP(const fs::path& path) {
    ifstream file(path, ios::binary);
    if (!file || file.get() != 'B' || file.get() != 'M') {
        throw runtime_error("Не удалось открыть BMP");
    }

    file.seekg(10);
    unsigned start = readNumber(file, 4);
    unsigned header = readNumber(file, 4);
    int width = int(readNumber(file, 4));
    int height = int(readNumber(file, 4));
    int planes = readNumber(file, 2);
    int bits = readNumber(file, 2);
    unsigned compression = readNumber(file, 4);

    if (header < 40 || start < 14ull + header || width <= 0 ||
        height == 0 || height == INT32_MIN || planes != 1) {
        throw runtime_error("Ошибочный заголовок BMP");
    }
    if ((bits != 24 && bits != 32) || compression != 0) {
        throw runtime_error("Нужен несжатый BMP 24 или 32 бита");
    }

    // Длина каждой строки в файле кратна четырём байтам.
    uint64_t rowBytes = uint64_t(width) * (bits / 8);
    while (rowBytes % 4 != 0) rowBytes++;
    if (start + rowBytes * abs(height) > fs::file_size(path)) {
        throw runtime_error("Недостаточно данных BMP");
    }

    Bitmap image(width, abs(height));
    for (int row = 0; row < image.Height(); row++) {
        file.seekg(start + row * rowBytes);
        int y = row;
        if (height > 0) y = height - 1 - row;  // строки записаны снизу вверх

        for (int x = 0; x < width; x++) {
            int blue = readNumber(file, 1);
            int green = readNumber(file, 1);
            int red = readNumber(file, 1);
            if (bits == 32) file.get();  // пропускаем прозрачность
            image.SetPixel(x, y, Pixel(red, green, blue));
        }
    }
    return image;
}

void writeNumber(ostream& file, unsigned number, int bytes) {
    for (int i = 0; i < bytes; i++) {
        file.put(number % 256);
        number /= 256;
    }
}

void saveBMP(const Bitmap& image, const fs::path& path) {
    uint64_t rowBytes = 3ull * image.Width();
    int padding = 0;
    while ((rowBytes + padding) % 4 != 0) padding++;
    uint64_t size = (rowBytes + padding) * image.Height();
    if (size > UINT32_MAX - 54) throw runtime_error("Слишком большой BMP");

    ofstream file(path, ios::binary);
    file.exceptions(ios::badbit | ios::failbit);
    file << "BM";
    writeNumber(file, size + 54, 4);  // размер файла
    writeNumber(file, 0, 4);          // резерв
    writeNumber(file, 54, 4);         // начало пикселей
    writeNumber(file, 40, 4);         // размер заголовка изображения
    writeNumber(file, image.Width(), 4);
    writeNumber(file, image.Height(), 4);
    writeNumber(file, 1, 2);          // одна плоскость
    writeNumber(file, 24, 2);         // 24 бита на пиксель
    writeNumber(file, 0, 4);          // без сжатия
    writeNumber(file, size, 4);
    writeNumber(file, 2835, 4);       // пикселей на метр по горизонтали
    writeNumber(file, 2835, 4);       // пикселей на метр по вертикали
    writeNumber(file, 0, 4);          // без палитры
    writeNumber(file, 0, 4);

    for (int y = image.Height() - 1; y >= 0; y--) {
        for (int x = 0; x < image.Width(); x++) {
            Pixel p = image.GetPixel(x, y);
            file.put(p.B);
            file.put(p.G);
            file.put(p.R);
        }
        writeNumber(file, 0, padding);
    }
    file.close();
}
