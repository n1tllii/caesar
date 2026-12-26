#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>

using namespace std;

// Частоты букв английского языка (%), a..z
static const double ENG[26] = {
    8.2, 1.5, 2.8, 4.3, 12.7, 2.2, 2.0, 6.1, 7.0, 0.15, 0.77, 4.0, 2.4,
    6.7, 7.5, 1.9, 0.095, 6.0, 6.3, 9.1, 2.8, 0.98, 2.4, 0.15, 2.0, 0.074 };

void usage() {
    cerr << "Использование:\n"
        << "encrypt <ключ> <исходный файл> <выходной файл>\n"
        << "decrypt <ключ> <исходный файл> <выходной файл>\n"
        << "bruteforce <файл>\n"
        << "crack <файл>\n";
}

// Сдвиг текста на k позиций (k нормализуется в 0..25)
string shiftText(const string& text, long long k) {
    int s = static_cast<int>(((k % 26) + 26) % 26);
    string res = text;
    for (char& c : res) {
        if (c >= 'a' && c <= 'z') c = 'a' + (c - 'a' + s) % 26;
        else if (c >= 'A' && c <= 'Z') c = 'A' + (c - 'A' + s) % 26;
    }
    return res;
}

bool readFile(const string& path, string& out) {
    ifstream in(path, ios::binary);
    if (!in) {
        cerr << "Ошибка: не удаётся открыть файл '" << path << "' для чтения.\n";
        return false;
    }
    stringstream ss;
    ss << in.rdbuf();
    out = ss.str();
    return true;
}

bool writeFile(const string& path, const string& data) {
    ofstream out(path, ios::binary);
    if (!out) {
        cerr << "Ошибка: не удаётся открыть файл '" << path << "' для записи.\n";
        return false;
    }
    out << data;
    if (!out) {
        cerr << "Ошибка: не удалось записать данные в '" << path << "'.\n";
        return false;
    }
    return true;
}

bool parseKey(const string& s, long long& key) {
    if (s.empty()) return false;
    char* end = nullptr;
    errno = 0;
    long long v = strtoll(s.c_str(), &end, 10);
    if (errno != 0 || *end != '\0') return false;
    key = v;
    return true;
}

// Самые частые пары букв английского языка и их доли (%)
static const unordered_map<string, double> BIGRAMS = {
    {"th", 3.56}, {"he", 3.07}, {"in", 2.43}, {"er", 2.05}, {"an", 1.99}, {"re", 1.85},
    {"on", 1.76}, {"at", 1.49}, {"en", 1.45}, {"nd", 1.35}, {"ti", 1.34}, {"es", 1.34},
    {"or", 1.28}, {"te", 1.20}, {"of", 1.17}, {"ed", 1.17}, {"is", 1.13}, {"it", 1.12},
    {"al", 1.09}, {"ar", 1.07}, {"st", 1.05}, {"to", 1.04}, {"nt", 1.04}, {"ng", 0.95},
    {"se", 0.93}, {"ha", 0.93}, {"as", 0.87}, {"ou", 0.87}, {"io", 0.83}, {"le", 0.83},
    {"ve", 0.83}, {"co", 0.79}, {"me", 0.79}, {"de", 0.76}, {"hi", 0.76}, {"ri", 0.73},
    {"ro", 0.73}, {"ic", 0.70}, {"ne", 0.69}, {"ea", 0.69}, {"ra", 0.69}, {"ce", 0.65} };

// Оценка "похожести на английский": чем больше, тем лучше
double scoreText(const string& text) {
    double score = 0;
    char prev = 0;  // предыдущая буква внутри слова
    for (char c : text) {
        if (c >= 'A' && c <= 'Z') c = c - 'A' + 'a';
        if (c < 'a' || c > 'z') { prev = 0; continue; }
        score += log(ENG[c - 'a'] / 100.0);
        if (prev) {
            auto it = BIGRAMS.find(string{ prev, c });
            if (it != BIGRAMS.end()) score += 1.0 + it->second;  // бонус за частую пару
        }
        prev = c;
    }
    return score;
}

// Находит ключ шифра: перебирает все 26 и выбирает самый правдоподобный текст
int findKey(const string& text) {
    int bestKey = 0;
    double bestScore = scoreText(text);
    for (int k = 1; k < 26; k++) {
        double score = scoreText(shiftText(text, -k));
        if (score > bestScore) {
            bestScore = score;
            bestKey = k;
        }
    }
    return bestKey;
}

int main(int argc, char* argv[]) {
    system("chcp 1251");
    system("cls");

    if (argc < 2) { usage(); return 1; }
    string cmd = argv[1];

    if (cmd == "encrypt" || cmd == "decrypt") {
        if (argc != 5) { usage(); return 1; }
        long long key;
        if (!parseKey(argv[2], key)) {
            cerr << "Ошибка: ключ должен быть целым числом, получено '" << argv[2] << "'.\n";
            usage();
            return 1;
        }
        string text;
        if (!readFile(argv[3], text)) return 1;
        string result = shiftText(text, cmd == "encrypt" ? key : -key);
        if (!writeFile(argv[4], result)) return 1;
        return 0;
    }

    if (cmd == "bruteforce") {
        if (argc != 3) { usage(); return 1; }
        string text;
        if (!readFile(argv[2], text)) return 1;
        for (int k = 0; k < 26; k++) {
            cout << "key " << (k < 10 ? " " : "") << k << ": " << shiftText(text, -k);
            if (text.empty() || text.back() != '\n') cout << '\n';
        }
        return 0;
    }

    if (cmd == "crack") {
        if (argc != 3) { usage(); return 1; }
        string text;
        if (!readFile(argv[2], text)) return 1;
        int k = findKey(text);
        cout << "Найден ключ: " << k << '\n' << shiftText(text, -k);
        if (text.empty() || text.back() != '\n') cout << '\n';
        return 0;
    }

    cerr << "Ошибка: неизвестная команда '" << cmd << "'.\n";
    usage();
    return 1;
}