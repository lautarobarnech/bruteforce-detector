#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>

const std::map<std::string, int> diasAntesDelMes = {
    {"Jan", 0},   {"Feb", 31},  {"Mar", 59},  {"Apr", 90},
    {"May", 120}, {"Jun", 151}, {"Jul", 181}, {"Aug", 212},
    {"Sep", 243}, {"Oct", 273}, {"Nov", 304}, {"Dec", 334},
};

int segundosDelAnio(const std::string &linea) {

    // Sacar cada parte de "Nov 21 22:02:40"
    std::string mes = linea.substr(0, 3);
    int dia = std::stoi(linea.substr(4, 2));
    int horas = std::stoi(linea.substr(7, 2));
    int minutos = std::stoi(linea.substr(10, 2));
    int segundos = std::stoi(linea.substr(13, 2));

    // (1 de enero = 0, 21 de noviembre = 324)
    int diaDelAnio = diasAntesDelMes.at(mes) + dia - 1;

    return diaDelAnio * 86400 + horas * 3600 + minutos * 60 + segundos;
}

bool contiene(const std::string &linea, const std::string &texto) {
    return linea.find(texto) != std::string::npos;
}

std::string sacarIp(const std::string &linea, const std::string &marca) {
    const size_t pos = linea.rfind(marca);
    const size_t inicio = pos + marca.size();
    const size_t fin = linea.find(" ", inicio);
    int largo = fin - inicio;
    return linea.substr(inicio, largo);
}

int main(int argc, char *argv[]) {

    if (argc < 2) {
        std::cerr << "Falta el archivo a analizar." << "\n";
        std::cerr << "Uso: ./bruteforce-detector <archivo>" << "\n";
        return 1;
    }

    std::ifstream archivo(argv[1]);
    if (!archivo) {
        std::cerr << "No se pudo abrir " << argv[1] << "\n";
        return 1;
    }

    std::string linea;
    long long contador = 0;
    std::map<std::string, long long> intentosPorIp;
    while (std::getline(archivo, linea)) {
        if (contiene(linea, "]: Failed password for ") ||
            contiene(linea, "]: Failed keyboard-interactive/pam for ")) {

            // Intento fallido de contraseña (password o keyboard-interactive): // suma 1
            contador++;
            // Sacar la IP: está entre "from " y el próximo espacio
            std::string ip = sacarIp(linea, "from ");
            intentosPorIp[ip]++;

        } else if (contiene(linea, "]: message repeated ") &&
                   contiene(linea, "[ Failed password for ")) {

            // rsyslog juntó varios intentos iguales: "message repeated N times"

            // Sacar cuántas veces se repitió el mensaje
            try {
                size_t pos = linea.find("repeated ");
                std::string resto = linea.substr(pos + 9);
                int n = std::stoi(resto);

                if (n >= 1) {
                    contador += n;
                    std::string ip = sacarIp(linea, "from ");
                    intentosPorIp[ip] += n;
                } else {
                    std::cerr << "Linea con numero invalido: " << linea << "\n";
                }

            } catch (const std::invalid_argument &e) {
                std::cerr << "Linea rota: " << linea << "\n";

            } catch (const std::out_of_range &e) {
                std::cerr << "Linea con numero invalido: " << linea << "\n";
            }

        } else if (contiene(linea, "]: PAM ") &&
                   contiene(linea, " more authentication failures")) {

            // PAM avisa que hubo N fallos más en la misma conexión

            // Sacar cuántos fallos más hubo
            try {
                size_t pos = linea.find("PAM ");
                std::string resto = linea.substr(pos + 4);
                int n = std::stoi(resto);

                if (n >= 1) {
                    contador += n;
                    std::string ip = sacarIp(linea, "rhost=");
                    intentosPorIp[ip] += n;
                } else {
                    std::cerr << "Linea con numero invalido: " << linea << "\n";
                }

            } catch (const std::invalid_argument &e) {
                std::cerr << "Linea rota: " << linea << "\n";

            } catch (const std::out_of_range &e) {
                std::cerr << "Linea con numero invalido: " << linea << "\n";
            }
        }
    }

    for (const auto &par : intentosPorIp) {
        std::cout << par.first << ": " << par.second << "\n";
    }

    std::cout << "Intentos Fallidos: " << contador << "\n";
    return 0;
}
