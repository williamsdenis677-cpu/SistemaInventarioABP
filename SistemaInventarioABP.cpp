#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <iomanip>
#include <cstdlib>
#include <cmath>
#include <thread>
#include <chrono>
#include <conio.h>
#include <ctime>
#include <algorithm>
#include <locale>
#include <stack>
#include <cctype>

#ifdef _WIN32
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#endif

using namespace std;

// Colores ANSI
#define RESET         "\033[0m"
#define NEGRITA       "\033[1m"
#define ATENUADO      "\033[2m"
#define ROJO          "\033[31m"
#define VERDE         "\033[32m"
#define AMARILLO      "\033[33m"
#define AZUL          "\033[34m"
#define CIAN          "\033[36m"
#define BLANCO        "\033[37m"
#define FONDO_AZUL    "\033[44m"

struct Articulo {
    int cod;
    string nom;
    string cat;
    int cant;
    double precio;
    string sucursal;
    string proveedor;
    string pasilloRack;

    Articulo()
        : cod(0), nom(""), cat(""), cant(0), precio(0.0),
        sucursal("San Pedro Sula"), proveedor("UTH Proveedores"), pasilloRack("Pasillo A-1") {
    }
};

struct NodoBST {
    Articulo dato;
    NodoBST* izquierda;
    NodoBST* derecha;

    NodoBST(Articulo art) : dato(art), izquierda(nullptr), derecha(nullptr) {}
};

stack<string> pilaHistorialMovimientos;

void habilitarANSIWindows() {
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD dwMode = 0;
        if (GetConsoleMode(hOut, &dwMode)) {
            dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
            SetConsoleMode(hOut, dwMode);
        }
    }
#endif
}

void limpiarPantalla() {
    cout << "\033[2J\033[H" << flush;
}

void inicializarConsolaVentana() {
#ifdef _WIN32
    habilitarANSIWindows();
    system("chcp 65001 > nul");
    system("title Inventario UTH v6.0");
    system("mode con cols=140 lines=46");
    HWND hwnd = GetConsoleWindow();
    if (hwnd != nullptr) {
        ShowWindow(hwnd, SW_MAXIMIZE);
    }
    habilitarANSIWindows();
#endif
}

void reproducirSonido(int tipo) {
#ifdef _WIN32
    if (tipo == 1) { Beep(1100, 70); Beep(1500, 90); }
    else if (tipo == 2) { Beep(400, 180); }
    else if (tipo == 3) { Beep(750, 20); }
#endif
}

void limpiarEntrada() {
    cin.clear();
    cin.ignore(32767, '\n');
}

void pausar() {
    cout << "\n  " << ATENUADO << "Presione [Enter] para volver al menu..." << RESET << flush;
    cin.get();
}

void escribirMaquina(const string& texto, int delayMs = 18) {
    for (size_t i = 0; i < texto.size(); i++) {
        cout << texto[i] << flush;
        this_thread::sleep_for(chrono::milliseconds(delayMs));
    }
}

string leerClaveOculta() {
    string clave = "";
    while (true) {
        int ch = _getch();
        if (ch == 13) {
            cout << "\n" << flush;
            break;
        }
        else if (ch == 8) {
            if (!clave.empty()) {
                clave.pop_back();
                cout << "\b \b" << flush;
            }
        }
        else if (ch >= 32 && ch <= 126) {
            clave.push_back((char)ch);
            cout << "*" << flush;
        }
    }
    return clave;
}

string obtenerTimestampActual() {
    time_t ahora = time(0);
    char buffer[80];
    tm tiempoLocal;
#ifdef _WIN32
    localtime_s(&tiempoLocal, &ahora);
#else
    tiempoLocal = *localtime(&ahora);
#endif
    strftime(buffer, sizeof(buffer), "%d/%m/%Y %H:%M:%S", &tiempoLocal);
    return string(buffer);
}

void registrarLog(const string& accion, const string& operador = "gerente") {
    string registro = "[" + obtenerTimestampActual() + "] " + accion;
    pilaHistorialMovimientos.push(registro);

    ofstream log("sistema_auditoria.log", ios::app);
    if (log.is_open()) {
        log << "[" << operador << "] - " << registro << "\n";
        log.close();
    }
}

string cifrarDescifrarXOR(string texto) {
    char clave = 'U';
    string resultado = texto;
    for (size_t i = 0; i < texto.size(); i++) {
        resultado[i] = texto[i] ^ clave;
    }
    return resultado;
}

int selectorHorizontal(const string& etiqueta, const vector<string>& opciones, int inicial = 0) {
    int idx = inicial;
    const char* spinner = "|/-\\";
    int tick = 0;

    while (true) {
        cout << "\r    " << etiqueta << " : ";
        for (size_t i = 0; i < opciones.size(); i++) {
            if ((int)i == idx) {
                cout << FONDO_AZUL << BLANCO << NEGRITA << " < " << opciones[i] << " > " << RESET << " ";
            }
            else {
                cout << ATENUADO << "[ " << opciones[i] << " ]" << RESET << " ";
            }
        }
        cout << CIAN << spinner[tick % 4] << RESET << "   " << flush;

        int tecla = _getch();
        if (tecla == 224 || tecla == 0) {
            reproducirSonido(3);
            tecla = _getch();
            if (tecla == 75 || tecla == 72) {
                idx = (idx - 1 + (int)opciones.size()) % (int)opciones.size();
            }
            else if (tecla == 77 || tecla == 80) {
                idx = (idx + 1) % (int)opciones.size();
            }
        }
        else if (tecla == 13) {
            reproducirSonido(1);
            cout << "\n";
            return idx;
        }
        tick++;
    }
}

// Operaciones del Arbol BST
NodoBST* insertarBST(NodoBST* raiz, Articulo art) {
    if (raiz == nullptr) {
        return new NodoBST(art);
    }
    if (art.cod < raiz->dato.cod) {
        raiz->izquierda = insertarBST(raiz->izquierda, art);
    }
    else if (art.cod > raiz->dato.cod) {
        raiz->derecha = insertarBST(raiz->derecha, art);
    }
    return raiz;
}

NodoBST* buscarEnBST(NodoBST* raiz, int codBuscado) {
    if (raiz == nullptr || raiz->dato.cod == codBuscado) {
        return raiz;
    }
    if (codBuscado < raiz->dato.cod) {
        return buscarEnBST(raiz->izquierda, codBuscado);
    }
    return buscarEnBST(raiz->derecha, codBuscado);
}

void liberarBST(NodoBST*& raiz) {
    if (raiz == nullptr) return;
    liberarBST(raiz->izquierda);
    liberarBST(raiz->derecha);
    delete raiz;
    raiz = nullptr;
}

void reconstruirBST(NodoBST*& raiz, const vector<Articulo>& bodega) {
    liberarBST(raiz);
    for (const auto& art : bodega) {
        raiz = insertarBST(raiz, art);
    }
}

void recolectarInOrden(NodoBST* raiz, vector<Articulo>& salida) {
    if (raiz == nullptr) return;
    recolectarInOrden(raiz->izquierda, salida);
    salida.push_back(raiz->dato);
    recolectarInOrden(raiz->derecha, salida);
}

// Animacion de bienvenida antes del login
void animacionBienvenidaInicial() {
    habilitarANSIWindows();
    limpiarPantalla();

    cout << "\n\n";
    cout << CIAN << NEGRITA;
    cout << "    ========================================================\n";
    cout << "    ";
    escribirMaquina("BIENVENIDO AL SISTEMA DE INVENTARIO UTH", 18);
    cout << "\n    ========================================================\n" << RESET;
    cout << "    Estudiante: Denis Williams (202510030162)\n\n" << flush;
    this_thread::sleep_for(chrono::milliseconds(200));

    const char* spin = "|/-\\";
    string pasos[] = {
        "Cargando modulos del sistema...",
        "Preparando arreglo, arbol BST y pila LIFO...",
        "Configurando bodegas y cifrado XOR...",
        "Todo listo para iniciar sesion."
    };

    for (int frame = 0; frame < 20; frame++) {
        cout << "\033[8;1H";
        int progreso = (std::min)(100, (frame + 1) * 5);
        int bloques = progreso * 30 / 100;
        int pasoActual = (std::min)(3, frame / 5);

        for (int i = 0; i < 4; i++) {
            if (i < pasoActual) {
                cout << "    " << VERDE << "[OK] " << pasos[i] << "                    " << RESET << "\n";
            }
            else if (i == pasoActual) {
                cout << "    " << AMARILLO << "[" << spin[frame % 4] << "] " << pasos[i] << "                    " << RESET << "\n";
            }
            else {
                cout << "    " << ATENUADO << "[ ] " << pasos[i] << "                    " << RESET << "\n";
            }
        }

        cout << "\n    Progreso: [" << VERDE;
        for (int b = 0; b < bloques; b++) cout << "#";
        cout << RESET;
        for (int b = bloques; b < 30; b++) cout << "-";
        cout << "] " << NEGRITA << setw(3) << progreso << "%" << RESET << "   \n" << flush;

        if (frame % 5 == 0) reproducirSonido(3);
        this_thread::sleep_for(chrono::milliseconds(80));
    }

    reproducirSonido(1);
    cout << "\n    " << VERDE << NEGRITA << "Presione cualquier tecla para ir al login..." << RESET << flush;
    (void)_getch();
}

// Login profesional con guia visible para companeros y token aleatorio de 6 digitos
bool pantallaLogin(string& operadorActivo) {
    string usuario, clave;
    int intentos = 3;

    while (intentos > 0) {
        limpiarPantalla();
        cout << "\n\n";
        cout << CIAN << NEGRITA << "  +----------------------------------------------------------------------------------+\n";
        cout << "  | " << RESET << FONDO_AZUL << BLANCO << NEGRITA << "  PORTAL DE AUTENTICACION - INVENTARIO UTH  " << RESET
            << CIAN << NEGRITA << "    |   " << VERDE << "MODO SEGURIDAD ACTIVO" << CIAN << NEGRITA << "  |\n";
        cout << "  +----------------------------------------------------------------------------------+\n" << RESET;

        cout << CIAN << "  | " << RESET << "Intentos restantes : " << AMARILLO << NEGRITA << intentos << " de 3" << RESET
            << "              |  " << CIAN << NEGRITA << "GUIA PARA COMPANEROS" << RESET << CIAN << "               |\n";
        cout << CIAN << "  | " << RESET << "Estado del sistema : " << VERDE << "Listo para validar" << RESET
            << "         |  Usuario : " << VERDE << NEGRITA << "gerente" << RESET << CIAN << "                    |\n";
        cout << CIAN << "  | " << RESET << "Fecha / Hora       : " << ATENUADO << obtenerTimestampActual() << RESET
            << "   |  Clave   : " << AMARILLO << NEGRITA << "UTH" << RESET << CIAN << "                        |\n";
        cout << CIAN << "  +----------------------------------------------------------------------------------+\n\n" << RESET;

        cout << "    " << NEGRITA << "1. Ingrese su usuario (visible): " << CIAN;
        cin >> usuario;
        cout << RESET;
        limpiarEntrada();

        cout << "    " << NEGRITA << "2. Ingrese su contrasena       : " << AMARILLO << flush;
        clave = leerClaveOculta();
        cout << RESET;

        if (usuario == "gerente" && clave == "UTH") {
            int tokenNumero = 100000 + (rand() % 900000);
            string tokenEsperado = "UTH-" + to_string(tokenNumero);
            string tokenIngresado;

            cout << "\n";
            cout << VERDE << "  +----------------------------------------------------------------------------------+\n";
            cout << "  | " << NEGRITA << "CREDENCIALES VALIDAS - VERIFICACION DE TOKEN ALEATORIO (2DO PASO)               " << RESET << VERDE << "|\n";
            cout << "  +----------------------------------------------------------------------------------+\n" << RESET;
            cout << "  | " << RESET << "Token generado para esta sesion : " << CIAN << NEGRITA << tokenEsperado << RESET
                << "                                    " << VERDE << "|\n";
            cout << "  | " << RESET << "Escriba exactamente el token     : " << AMARILLO << "UTH-XXXXXX" << RESET
                << " (o solo los 6 digitos)           " << VERDE << "|\n";
            cout << "  +----------------------------------------------------------------------------------+\n\n" << RESET;

            cout << "    " << NEGRITA << "Ingrese el token : " << CIAN;
            getline(cin, tokenIngresado);
            cout << RESET;

            bool tokenValido = (tokenIngresado == tokenEsperado) || (tokenIngresado == to_string(tokenNumero));
            if (!tokenValido) {
                reproducirSonido(2);
                registrarLog("TOKEN_FALLIDO - Usuario " + usuario, usuario);
                intentos--;
                cout << "\n    " << ROJO << NEGRITA << "[ERROR] El token ingresado no coincide con " << tokenEsperado << "." << RESET << "\n" << flush;
                this_thread::sleep_for(chrono::milliseconds(1100));
                continue;
            }

            operadorActivo = usuario;
            reproducirSonido(1);
            registrarLog("LOGIN_EXITOSO - Usuario " + operadorActivo + " (" + tokenEsperado + ")", operadorActivo);
            cout << "\n    " << VERDE << NEGRITA << "[OK] Autenticacion completada con exito. Cargando panel..." << RESET << "\n" << flush;
            this_thread::sleep_for(chrono::milliseconds(650));
            return true;
        }
        else {
            reproducirSonido(2);
            registrarLog("LOGIN_FALLIDO - Intento con usuario: " + usuario, usuario);
            intentos--;
            cout << "\n    " << ROJO << NEGRITA << "[ERROR] Usuario o contrasena incorrectos. Revise la guia superior." << RESET << "\n" << flush;
            this_thread::sleep_for(chrono::milliseconds(1000));
        }
    }

    limpiarPantalla();
    cout << "\n\n    " << ROJO << NEGRITA << "Se agotaron los 3 intentos de acceso. Cerrando sistema..." << RESET << "\n\n";
    this_thread::sleep_for(chrono::milliseconds(1000));
    return false;
}

void mostrarCabeceraVentana(const string& seccionActiva, const string& operadorActivo = "gerente") {
    limpiarPantalla();
    cout << CIAN << "  +----------------------------------------------------------------------------------------------------------+\n";
    cout << "  | " << FONDO_AZUL << BLANCO << NEGRITA << " INVENTARIO UTH   | Usuario: " << operadorActivo << "   | Hora: " << obtenerTimestampActual() << " " << RESET << CIAN << "  |\n";
    cout << "  +----------------------------------------------------------------------------------------------------------+\n" << RESET;
    cout << "   " << AZUL << NEGRITA << "Seccion: " << BLANCO << seccionActiva << RESET << "\n";
    cout << "  ------------------------------------------------------------------------------------------------------------\n\n";
}

// Persistencia en archivo con cifrado XOR
void guardarArchivo(const vector<Articulo>& bodega) {
    ofstream archivo("inventario_core.dat");
    if (!archivo.is_open()) return;
    archivo.imbue(locale("C"));

    archivo << cifrarDescifrarXOR(to_string(bodega.size())) << "\n";
    for (size_t i = 0; i < bodega.size(); i++) {
        archivo << cifrarDescifrarXOR(to_string(bodega[i].cod)) << "\n";
        archivo << cifrarDescifrarXOR(bodega[i].nom) << "\n";
        archivo << cifrarDescifrarXOR(bodega[i].cat) << "\n";
        archivo << cifrarDescifrarXOR(to_string(bodega[i].cant)) << "\n";
        archivo << cifrarDescifrarXOR(to_string(bodega[i].precio)) << "\n";
        archivo << cifrarDescifrarXOR(bodega[i].sucursal) << "\n";
        archivo << cifrarDescifrarXOR(bodega[i].proveedor) << "\n";
        archivo << cifrarDescifrarXOR(bodega[i].pasilloRack) << "\n";
    }
    archivo.close();
}

void cargarArchivo(vector<Articulo>& bodega, NodoBST*& raizBST) {
    ifstream archivo("inventario_core.dat");
    if (!archivo.is_open()) return;
    archivo.imbue(locale("C"));

    try {
        string linea;
        if (!getline(archivo, linea) || linea.empty()) return;
        int total = stoi(cifrarDescifrarXOR(linea));
        if (total < 0 || total > 500000) return;

        vector<Articulo> temp;
        for (int i = 0; i < total; i++) {
            Articulo aux;
            if (!getline(archivo, linea)) break; aux.cod = stoi(cifrarDescifrarXOR(linea));
            if (!getline(archivo, linea)) break; aux.nom = cifrarDescifrarXOR(linea);
            if (!getline(archivo, linea)) break; aux.cat = cifrarDescifrarXOR(linea);
            if (!getline(archivo, linea)) break; aux.cant = stoi(cifrarDescifrarXOR(linea));
            if (!getline(archivo, linea)) break; aux.precio = stod(cifrarDescifrarXOR(linea));
            if (!getline(archivo, linea)) break; aux.sucursal = cifrarDescifrarXOR(linea);
            if (!getline(archivo, linea)) break; aux.proveedor = cifrarDescifrarXOR(linea);
            if (!getline(archivo, linea)) break; aux.pasilloRack = cifrarDescifrarXOR(linea);
            temp.push_back(aux);
        }
        bodega = move(temp);
        reconstruirBST(raizBST, bodega);
    }
    catch (...) {
        bodega.clear();
        liberarBST(raizBST);
    }
    archivo.close();
}

int buscarIndiceLineal(const vector<Articulo>& bodega, int codBuscado) {
    for (size_t i = 0; i < bodega.size(); i++) {
        if (bodega[i].cod == codBuscado) return (int)i;
    }
    return -1;
}

int busquedaBinariaPorCodigo(const vector<Articulo>& bodega, int codigoBuscado) {
    int izquierda = 0;
    int derecha = (int)bodega.size() - 1;

    while (izquierda <= derecha) {
        int medio = izquierda + (derecha - izquierda) / 2;
        if (bodega[medio].cod == codigoBuscado) return medio;
        if (bodega[medio].cod < codigoBuscado) izquierda = medio + 1;
        else derecha = medio - 1;
    }
    return -1;
}

// Tabla interactiva con paginacion usando flechas izquierda/derecha y ESC
void mostrarTablaPaginada(const vector<Articulo>& lista, const string& titulo, const string& operadorActivo) {
    if (lista.empty()) {
        mostrarCabeceraVentana(titulo, operadorActivo);
        cout << "    " << AMARILLO << "No hay registros para mostrar." << RESET << "\n";
        pausar();
        return;
    }

    const int porPagina = 15;
    int totalPaginas = (std::max)(1, (int)((lista.size() + porPagina - 1) / porPagina));
    int pagina = 0;

    while (true) {
        mostrarCabeceraVentana(titulo, operadorActivo);
        int inicio = pagina * porPagina;
        int fin = (std::min)((int)lista.size(), inicio + porPagina);

        cout << CIAN << "  +--------+-------------------------------+--------------+--------------+----------+----------+\n";
        cout << "  | CODIGO | DESCRIPCION                   | PASILLO/RACK | SUCURSAL     | STOCK    | PRECIO   |\n";
        cout << "  +--------+-------------------------------+--------------+--------------+----------+----------+\n" << RESET;

        for (int i = inicio; i < fin; i++) {
            string estadoStock = string(VERDE) + "[Opt]" + RESET;
            if (lista[i].cant == 0) estadoStock = string(ROJO) + "[Agt]" + RESET;
            else if (lista[i].cant <= 5) estadoStock = string(AMARILLO) + "[Crit]" + RESET;

            cout << CIAN << "  | " << RESET << setw(6) << left << lista[i].cod
                << CIAN << " | " << RESET << setw(29) << left << lista[i].nom.substr(0, 29)
                << CIAN << " | " << RESET << setw(12) << left << lista[i].pasilloRack.substr(0, 12)
                << CIAN << " | " << RESET << setw(12) << left << lista[i].sucursal.substr(0, 12)
                << CIAN << " | " << RESET << setw(3) << right << lista[i].cant << estadoStock
                << CIAN << " | $" << RESET << setw(7) << right << fixed << setprecision(2) << lista[i].precio
                << CIAN << " |\n" << RESET;
        }
        cout << CIAN << "  +--------+-------------------------------+--------------+--------------+----------+----------+\n" << RESET;
        cout << "\n    Pagina " << NEGRITA << (pagina + 1) << "/" << totalPaginas << RESET
            << " (Total: " << lista.size() << " registros)  |  "
            << CIAN << "[<- / ->] Cambiar pagina" << RESET << "  |  "
            << AMARILLO << "[ESC o Enter] Salir" << RESET << "\n" << flush;

        int tecla = _getch();
        if (tecla == 224 || tecla == 0) {
            tecla = _getch();
            if (tecla == 75 && pagina > 0) {
                reproducirSonido(3);
                pagina--;
            }
            else if (tecla == 77 && pagina < totalPaginas - 1) {
                reproducirSonido(3);
                pagina++;
            }
        }
        else if (tecla == 27 || tecla == 13) {
            reproducirSonido(1);
            break;
        }
    }
}

// Submenu interactivo con flechas para BST y tiempos (carga masiva configurable)
void moduloBenchmarkYArbol(vector<Articulo>& bodega, NodoBST*& raizBST, const string& operadorActivo) {
    vector<string> subOpciones = {
        "Buscar codigo y medir tiempos (Secuencial vs Binaria vs BST)",
        "Ver recorrido In-Orden del Arbol BST (paginado)",
        "Carga masiva de productos de prueba (5,000 a 100,000)",
        "Volver al menu principal"
    };
    int sel = 0;

    while (true) {
        mostrarCabeceraVentana("Arbol BST y Comparacion de Tiempos", operadorActivo);
        cout << "    Total actual en memoria y BST: " << VERDE << NEGRITA << bodega.size() << " productos" << RESET << "\n";
        cout << "    Use " << CIAN << "[Flechas Arriba/Abajo]" << RESET << ", " << VERDE << "[Enter]" << RESET << " o " << AMARILLO << "[ESC]" << RESET << " para volver:\n\n";

        for (int i = 0; i < (int)subOpciones.size(); i++) {
            if (i == sel) {
                cout << "    " << FONDO_AZUL << BLANCO << NEGRITA << " >> " << subOpciones[i] << " << " << RESET << "\n";
            }
            else {
                cout << "    " << ATENUADO << "    " << subOpciones[i] << RESET << "\n";
            }
        }
        cout << flush;

        int tecla = _getch();
        if (tecla == 27) {
            reproducirSonido(1);
            return;
        }
        if (tecla == 224 || tecla == 0) {
            reproducirSonido(3);
            tecla = _getch();
            if (tecla == 72) sel = (sel - 1 + (int)subOpciones.size()) % (int)subOpciones.size();
            else if (tecla == 80) sel = (sel + 1) % (int)subOpciones.size();
        }
        else if (tecla == 13) {
            reproducirSonido(1);
            if (sel == 3) return;

            if (sel == 2) {
                cout << "\n";
                int idxCant = selectorHorizontal(
                    "Cantidad a cargar",
                    { "5,000", "25,000", "50,000", "100,000" },
                    0
                );

                int cantidades[] = { 5000, 25000, 50000, 100000 };
                int cantidadCargar = cantidades[idxCant];

                int mayorCodigoActual = 9999;
                for (const auto& item : bodega) {
                    if (item.cod > mayorCodigoActual) mayorCodigoActual = item.cod;
                }
                int inicioCod = mayorCodigoActual + 1;
                int ultimoCodGenerado = inicioCod + cantidadCargar - 1;

                cout << "\n    Generando " << CIAN << cantidadCargar << RESET << " productos (codigos del "
                    << AMARILLO << inicioCod << RESET << " al " << AMARILLO << ultimoCodGenerado << RESET << ")...\n" << flush;

                bodega.reserve(bodega.size() + cantidadCargar);
                for (int i = 0; i < cantidadCargar; i++) {
                    Articulo dummy;
                    dummy.cod = inicioCod + i;
                    dummy.nom = "Sensor Bodega #" + to_string(dummy.cod);
                    dummy.cat = "Sensores";
                    dummy.cant = (i % 50) + 1;
                    dummy.precio = 15.50 + (i % 100);
                    dummy.sucursal = (i % 2 == 0) ? "San Pedro Sula" : "Tegucigalpa";
                    dummy.proveedor = "UTH Proveedores";
                    dummy.pasilloRack = (i % 3 == 0) ? "Pasillo A-1" : ((i % 3 == 1) ? "Pasillo B-1" : "Pasillo C-1");
                    bodega.push_back(dummy);
                }

                reconstruirBST(raizBST, bodega);
                guardarArchivo(bodega);
                registrarLog("CARGA_MASIVA - Se cargaron " + to_string(cantidadCargar) + " registros (hasta cod " + to_string(ultimoCodGenerado) + ")", operadorActivo);

                cout << "    " << VERDE << "Listo. Total actual en sistema: " << bodega.size() << " articulos." << RESET << "\n";
                cout << "    " << CIAN << "Tip para probar tiempos: busca el codigo " << ultimoCodGenerado << " (el ultimo generado)." << RESET << "\n";
                pausar();
            }
            else if (sel == 1) {
                vector<Articulo> ordenBST;
                recolectarInOrden(raizBST, ordenBST);
                mostrarTablaPaginada(ordenBST, "Recorrido In-Orden del Arbol BST", operadorActivo);
            }
            else if (sel == 0) {
                if (bodega.empty()) {
                    cout << "\n    " << AMARILLO << "Primero registre productos o realice una carga masiva." << RESET << "\n";
                    pausar();
                    continue;
                }

                int maxCod = 0;
                for (const auto& item : bodega) {
                    if (item.cod > maxCod) maxCod = item.cod;
                }

                int codBuscado;
                cout << "\n    Codigo a buscar (ej. " << maxCod << " para el ultimo): ";
                if (!(cin >> codBuscado)) {
                    limpiarEntrada();
                    pausar();
                    continue;
                }
                limpiarEntrada();

                cout << "\n    Midiendo tiempos ";
                for (int k = 0; k < 12; k++) {
                    cout << CIAN << "#" << RESET << flush;
                    this_thread::sleep_for(chrono::milliseconds(25));
                }
                cout << "\n";

                auto t1_inicio = chrono::high_resolution_clock::now();
                int idxLineal = buscarIndiceLineal(bodega, codBuscado);
                auto t1_fin = chrono::high_resolution_clock::now();
                long long tSec = chrono::duration_cast<chrono::nanoseconds>(t1_fin - t1_inicio).count();

                sort(bodega.begin(), bodega.end(), [](const Articulo& a, const Articulo& b) { return a.cod < b.cod; });

                auto t2_inicio = chrono::high_resolution_clock::now();
                int idxBin = busquedaBinariaPorCodigo(bodega, codBuscado);
                auto t2_fin = chrono::high_resolution_clock::now();
                long long tBin = chrono::duration_cast<chrono::nanoseconds>(t2_fin - t2_inicio).count();

                auto t3_inicio = chrono::high_resolution_clock::now();
                NodoBST* nodoEncontrado = buscarEnBST(raizBST, codBuscado);
                auto t3_fin = chrono::high_resolution_clock::now();
                long long tBST = chrono::duration_cast<chrono::nanoseconds>(t3_fin - t3_inicio).count();

                long long mayorTiempo = (std::max)({ tSec, tBin, tBST, 1LL });
                int barSec = (std::max)(1, (int)(tSec * 25 / mayorTiempo));
                int barBin = (std::max)(1, (int)(tBin * 25 / mayorTiempo));
                int barBST = (std::max)(1, (int)(tBST * 25 / mayorTiempo));

                cout << "\n    Tiempos medidos con N = " << bodega.size() << ":\n";
                cout << "    - Secuencial (Vector) : " << AMARILLO << setw(12) << left << (to_string(tSec) + " ns") << RESET << " | ";
                for (int b = 0; b < barSec; b++) cout << AMARILLO << "#" << RESET;
                cout << "\n";

                cout << "    - Binaria (Ordenado)  : " << VERDE << setw(12) << left << (to_string(tBin) + " ns") << RESET << " | ";
                for (int b = 0; b < barBin; b++) cout << VERDE << "#" << RESET;
                cout << "\n";

                cout << "    - Arbol BST           : " << CIAN << setw(12) << left << (to_string(tBST) + " ns") << RESET << " | ";
                for (int b = 0; b < barBST; b++) cout << CIAN << "#" << RESET;
                cout << "\n";

                string masRapido = "Arbol BST";
                long long menorTiempo = tBST;
                if (tBin < menorTiempo) { menorTiempo = tBin; masRapido = "Busqueda Binaria"; }
                if (tSec < menorTiempo) { menorTiempo = tSec; masRapido = "Busqueda Secuencial"; }
                cout << "\n    " << VERDE << "Menor tiempo en esta prueba: " << masRapido << " (" << menorTiempo << " ns)" << RESET << "\n";

                if (idxLineal != -1 && idxBin != -1 && nodoEncontrado != nullptr) {
                    cout << "    " << CIAN << "Producto hallado: " << RESET
                        << nodoEncontrado->dato.nom << " | Stock: " << nodoEncontrado->dato.cant
                        << " | Ubicacion: " << nodoEncontrado->dato.pasilloRack << "\n";
                    registrarLog("BUSQUEDA_TIEMPOS - Codigo " + to_string(codBuscado), operadorActivo);
                }
                else {
                    cout << "    " << ROJO << "No se encontro el codigo " << codBuscado << "." << RESET << "\n";
                }
                pausar();
            }
        }
    }
}

void mostrarPilaHistorial(const string& operadorActivo) {
    mostrarCabeceraVentana("Historial Reciente en Pila (LIFO)", operadorActivo);

    if (pilaHistorialMovimientos.empty()) {
        cout << "    " << AMARILLO << "La pila de movimientos esta vacia." << RESET << "\n";
        pausar();
        return;
    }

    cout << "    " << CIAN << "Ultimo movimiento arriba (TOPE DE LA PILA):" << RESET << "\n\n";
    stack<string> copiaPila = pilaHistorialMovimientos;
    int nivel = 1;

    while (!copiaPila.empty() && nivel <= 15) {
        if (nivel == 1) {
            cout << "    " << VERDE << NEGRITA << "[TOPE]     -> " << copiaPila.top() << RESET << "\n";
        }
        else {
            cout << "    " << ATENUADO << "[Nivel " << setw(2) << nivel << "] -> " << copiaPila.top() << RESET << "\n";
        }
        copiaPila.pop();
        nivel++;
    }
    pausar();
}

string leerTextoNoVacio(const string& etiqueta) {
    string texto;
    while (true) {
        cout << "    " << etiqueta;
        getline(cin, texto);

        bool tieneCaracterValido = false;
        for (char c : texto) {
            if (!isspace((unsigned char)c)) {
                tieneCaracterValido = true;
                break;
            }
        }

        if (tieneCaracterValido) {
            return texto;
        }
        reproducirSonido(2);
        cout << "    " << ROJO << "Este campo no puede quedar vacio. Intente de nuevo." << RESET << "\n";
    }
}

void registrarArticulo(vector<Articulo>& bodega, NodoBST*& raizBST, const string& operadorActivo) {
    mostrarCabeceraVentana("Registrar Producto", operadorActivo);

    Articulo nuevo;
    cout << "    Codigo ID numerico : ";
    while (!(cin >> nuevo.cod) || nuevo.cod <= 0) {
        reproducirSonido(2);
        cout << "    " << ROJO << "Ingrese un numero entero mayor a 0: " << RESET;
        limpiarEntrada();
    }
    limpiarEntrada();

    if (buscarEnBST(raizBST, nuevo.cod) != nullptr) {
        reproducirSonido(2);
        cout << "\n    " << ROJO << "Ya existe un producto con ese codigo." << RESET << "\n";
        pausar();
        return;
    }

    nuevo.nom = leerTextoNoVacio("Nombre del producto: ");
    nuevo.cat = leerTextoNoVacio("Categoria          : ");

    int idxSuc = selectorHorizontal("Sucursal", { "San Pedro Sula", "Tegucigalpa" }, 0);
    nuevo.sucursal = (idxSuc == 1) ? "Tegucigalpa" : "San Pedro Sula";

    int idxPas = selectorHorizontal("Pasillo / Rack", { "Pasillo A-1", "Pasillo B-1", "Pasillo C-1" }, 0);
    if (idxPas == 1) nuevo.pasilloRack = "Pasillo B-1";
    else if (idxPas == 2) nuevo.pasilloRack = "Pasillo C-1";
    else nuevo.pasilloRack = "Pasillo A-1";

    nuevo.proveedor = leerTextoNoVacio("Proveedor          : ");

    cout << "    Cantidad inicial   : ";
    while (!(cin >> nuevo.cant) || nuevo.cant < 0) {
        cout << "    " << ROJO << "Ingrese una cantidad valida (>= 0): " << RESET;
        limpiarEntrada();
    }
    limpiarEntrada();

    cout << "    Precio unitario ($): $";
    while (!(cin >> nuevo.precio) || nuevo.precio < 0.0) {
        cout << "    " << ROJO << "Ingrese un precio valido (>= 0): " << RESET;
        limpiarEntrada();
    }
    limpiarEntrada();

    bodega.push_back(nuevo);
    raizBST = insertarBST(raizBST, nuevo);
    guardarArchivo(bodega);
    registrarLog("REGISTRO - Cod: " + to_string(nuevo.cod) + " (" + nuevo.nom + ") en " + nuevo.pasilloRack, operadorActivo);
    reproducirSonido(1);

    cout << "\n    " << VERDE << "Producto guardado y agregado al arbol BST." << RESET << "\n";
    pausar();
}

void mostrarInventarioOrdenado(vector<Articulo>& bodega, const string& operadorActivo) {
    mostrarCabeceraVentana("Ordenar y Consultar Inventario", operadorActivo);
    if (bodega.empty()) {
        cout << "    " << AMARILLO << "No hay productos registrados." << RESET << "\n";
        pausar();
        return;
    }

    int criterio = selectorHorizontal(
        "Ordenar por",
        { "Codigo", "Nombre", "Categoria", "Mayor Stock" },
        0
    );

    if (criterio == 1) {
        sort(bodega.begin(), bodega.end(), [](const Articulo& a, const Articulo& b) { return a.nom < b.nom; });
    }
    else if (criterio == 2) {
        sort(bodega.begin(), bodega.end(), [](const Articulo& a, const Articulo& b) { return a.cat < b.cat; });
    }
    else if (criterio == 3) {
        sort(bodega.begin(), bodega.end(), [](const Articulo& a, const Articulo& b) { return a.cant > b.cant; });
    }
    else {
        sort(bodega.begin(), bodega.end(), [](const Articulo& a, const Articulo& b) { return a.cod < b.cod; });
    }

    registrarLog("CONSULTA_INVENTARIO - Criterio #" + to_string(criterio + 1), operadorActivo);
    mostrarTablaPaginada(bodega, "Inventario Ordenado", operadorActivo);
}

void moverStock(vector<Articulo>& bodega, NodoBST*& raizBST, bool esEntrada, const string& operadorActivo) {
    mostrarCabeceraVentana(esEntrada ? "Entrada de Stock (+)" : "Salida de Stock (-)", operadorActivo);
    if (bodega.empty()) {
        cout << "    " << AMARILLO << "No hay productos en bodega." << RESET << "\n";
        pausar();
        return;
    }

    int cod, cant;
    cout << "    Codigo del producto: ";
    if (!(cin >> cod)) { limpiarEntrada(); pausar(); return; }
    limpiarEntrada();

    int idx = buscarIndiceLineal(bodega, cod);
    if (idx == -1) {
        cout << "\n    " << ROJO << "Codigo no encontrado." << RESET << "\n";
        pausar();
        return;
    }

    cout << "    Producto     : " << bodega[idx].nom << "\n";
    cout << "    Ubicacion    : " << bodega[idx].pasilloRack << "\n";
    cout << "    Stock actual : " << bodega[idx].cant << "\n";
    cout << "    Cantidad     : ";
    if (!(cin >> cant) || cant <= 0) {
        limpiarEntrada();
        cout << "\n    " << ROJO << "Cantidad invalida." << RESET << "\n";
        pausar();
        return;
    }
    limpiarEntrada();

    if (!esEntrada && cant > bodega[idx].cant) {
        cout << "\n    " << ROJO << "No hay suficiente stock para esa salida." << RESET << "\n";
        pausar();
        return;
    }

    if (esEntrada) bodega[idx].cant += cant;
    else bodega[idx].cant -= cant;

    reconstruirBST(raizBST, bodega);
    guardarArchivo(bodega);
    registrarLog((esEntrada ? "ENTRADA" : "SALIDA") + string(" - Cod: ") + to_string(cod) + " | Cant: " + to_string(cant), operadorActivo);
    reproducirSonido(1);
    cout << "\n    " << VERDE << "Stock actualizado. Nuevo total: " << bodega[idx].cant << RESET << "\n";
    pausar();
}

void mostrarDashboardEjecutivo(const vector<Articulo>& bodega, const string& operadorActivo) {
    mostrarCabeceraVentana("Resumen de Bodega", operadorActivo);

    double valorTotal = 0;
    int unidadesTotales = 0, criticos = 0, stockSPS = 0, stockTGU = 0;
    int itemsPasilloA = 0, itemsPasilloB = 0, itemsPasilloC = 0;

    for (const auto& a : bodega) {
        valorTotal += (a.cant * a.precio);
        unidadesTotales += a.cant;
        if (a.cant <= 5) criticos++;
        if (a.sucursal == "San Pedro Sula") stockSPS += a.cant;
        else stockTGU += a.cant;

        if (a.pasilloRack == "Pasillo A-1") itemsPasilloA++;
        else if (a.pasilloRack == "Pasillo B-1") itemsPasilloB++;
        else if (a.pasilloRack == "Pasillo C-1") itemsPasilloC++;
    }

    cout << "    Valor total estimado : " << VERDE << NEGRITA << "$" << fixed << setprecision(2) << valorTotal << RESET << "\n";
    cout << "    Unidades totales     : " << AZUL << NEGRITA << unidadesTotales << RESET << "\n";
    cout << "    Articulos criticos   : " << AMARILLO << NEGRITA << criticos << RESET << " (stock <= 5)\n";
    cout << "    San Pedro Sula / TGU : " << stockSPS << " / " << stockTGU << " unidades\n";
    cout << "    Nodos BST / Pila     : " << bodega.size() << " / " << pilaHistorialMovimientos.size() << "\n\n";

    cout << "    Ocupacion por pasillo:\n";
    cout << "    - Pasillo A-1 (" << setw(6) << itemsPasilloA << "): ";
    for (int i = 0; i < (std::min)(itemsPasilloA, 40); i++) cout << VERDE << "#" << RESET;
    cout << "\n    - Pasillo B-1 (" << setw(6) << itemsPasilloB << "): ";
    for (int i = 0; i < (std::min)(itemsPasilloB, 40); i++) cout << AMARILLO << "#" << RESET;
    cout << "\n    - Pasillo C-1 (" << setw(6) << itemsPasilloC << "): ";
    for (int i = 0; i < (std::min)(itemsPasilloC, 40); i++) cout << AZUL << "#" << RESET;
    cout << "\n";

    pausar();
}

void mostrarMapaPlantaBodega(const vector<Articulo>& bodega, const string& operadorActivo) {
    mostrarCabeceraVentana("Mapa de Pasillos", operadorActivo);
    int itemsA = 0, itemsB = 0, itemsC = 0;
    int unidA = 0, unidB = 0, unidC = 0;

    for (const auto& a : bodega) {
        if (a.pasilloRack == "Pasillo A-1") { itemsA++; unidA += a.cant; }
        else if (a.pasilloRack == "Pasillo B-1") { itemsB++; unidB += a.cant; }
        else if (a.pasilloRack == "Pasillo C-1") { itemsC++; unidC += a.cant; }
    }

    cout << CIAN << "     [ ANDEN 1 ]                 [ ANDEN 2 ]                 [ RECEPCION ]\n";
    cout << "          ||                          ||                          |||\n";
    cout << "     =====[==]========================[==]========================[===]=====\n";
    cout << "     |  +---------------------+  +---------------------+  +---------------------+  |\n";
    cout << "     |  | PASILLO A-1         |  | PASILLO B-1         |  | PASILLO C-1         |  |\n";
    cout << "     |  | Items: " << setw(11) << left << itemsA << " |  | Items: " << setw(11) << left << itemsB << " |  | Items: " << setw(11) << left << itemsC << " |  |\n";
    cout << "     |  | Unid : " << setw(11) << left << unidA << " |  | Unid : " << setw(11) << left << unidB << " |  | Unid : " << setw(11) << left << unidC << " |  |\n";
    cout << "     |  +---------------------+  +---------------------+  +---------------------+  |\n";
    cout << "     |___________________________________________________________________________|\n\n" << RESET;

    cout << "    Carga visual por pasillo:\n";
    cout << "    - Pasillo A-1: ";
    for (int i = 0; i < (std::min)(itemsA, 25); i++) cout << VERDE << "#" << RESET;
    cout << " (" << itemsA << " items)\n";

    cout << "    - Pasillo B-1: ";
    for (int i = 0; i < (std::min)(itemsB, 25); i++) cout << AMARILLO << "#" << RESET;
    cout << " (" << itemsB << " items)\n";

    cout << "    - Pasillo C-1: ";
    for (int i = 0; i < (std::min)(itemsC, 25); i++) cout << AZUL << "#" << RESET;
    cout << " (" << itemsC << " items)\n";

    pausar();
}

void generarOrdenCompraAutomatica(const vector<Articulo>& bodega, const string& operadorActivo) {
    mostrarCabeceraVentana("Orden de Reabastecimiento", operadorActivo);
    ofstream orden("orden_reabastecimiento.txt");
    orden << "ORDEN DE COMPRA - BODEGA UTH\nFecha: " << obtenerTimestampActual() << "\n\n";
    int count = 0;
    for (const auto& a : bodega) {
        if (a.cant <= 5) {
            orden << "Codigo: " << a.cod << " | Producto: " << a.nom << " | Proveedor: " << a.proveedor << " | Stock: " << a.cant << "\n";
            count++;
        }
    }
    orden.close();
    registrarLog("ORDEN_COMPRA - " + to_string(count) + " articulos con stock <= 5", operadorActivo);
    cout << "    " << VERDE << "Se genero 'orden_reabastecimiento.txt' con " << count << " articulos." << RESET << "\n";
    pausar();
}

void mostrarSeccionApoyo(const string& operadorActivo) {
    mostrarCabeceraVentana("Apoyo", operadorActivo);

    cout << CIAN << "    +----------------------------------------------------------------------------------+\n";
    cout << "    | " << NEGRITA << AMARILLO << "APOYO" << RESET << CIAN << "                                                                              |\n";
    cout << "    | " << VERDE << "NOHEMI ELIZABETH ALVARENGA LAINEZ                                                 " << CIAN << "|\n";
    cout << "    | " << AZUL << "BRYAN DAVID CERNA MALDONADO                                                       " << CIAN << "|\n";
    cout << "    | " << AZUL << "BRAYAN ARIEL DUARTE RODRIGUEZ                                                     " << CIAN << "|\n";
    cout << "    | " << AZUL << "KEVIN FERNANDO AVILA LOPEZ                                                        " << CIAN << "|\n";
    cout << "    |                                                                                  |\n";
    cout << "    | " << AMARILLO << "         (o)               O                 O                 O                " << CIAN << "|\n";
    cout << "    | " << BLANCO << "         /|\\              /|\\               /|\\               /|\\               " << CIAN << "|\n";
    cout << "    | " << BLANCO << "         / \\              / \\               / \\               / \\               " << CIAN << "|\n";
    cout << "    |                                                                                  |\n";
    cout << "    | " << ROJO << NEGRITA << "                          .---.   .---.                                       " << CIAN << "|\n";
    cout << "    | " << ROJO << NEGRITA << "                         /     \\ /     \\                                      " << CIAN << "|\n";
    cout << "    | " << ROJO << NEGRITA << "                        |       v       |                                     " << CIAN << "|\n";
    cout << "    | " << ROJO << NEGRITA << "                         \\             /                                      " << CIAN << "|\n";
    cout << "    | " << ROJO << NEGRITA << "                          \\           /                                       " << CIAN << "|\n";
    cout << "    | " << ROJO << NEGRITA << "                           \\         /                                        " << CIAN << "|\n";
    cout << "    | " << ROJO << NEGRITA << "                            \\       /                                         " << CIAN << "|\n";
    cout << "    | " << ROJO << NEGRITA << "                             \\     /                                          " << CIAN << "|\n";
    cout << "    | " << ROJO << NEGRITA << "                              \\   /                                           " << CIAN << "|\n";
    cout << "    | " << ROJO << NEGRITA << "                               \\ /                                            " << CIAN << "|\n";
    cout << "    | " << ROJO << NEGRITA << "                                v                                             " << CIAN << "|\n";
    cout << "    +----------------------------------------------------------------------------------+\n" << RESET;

    pausar();
}

int menuInteractivo(const vector<Articulo>& bodega, const string& operadorActivo) {
    int seleccion = 0;
    const int totalOpciones = 12;
    string opciones[totalOpciones] = {
        "[1]  Ver mapa de pasillos",
        "[2]  Registrar producto",
        "[3]  Ordenar y ver inventario",
        "[4]  Entrada de stock (+)",
        "[5]  Salida de stock (-)",
        "[6]  Arbol BST y comparacion de tiempos",
        "[7]  Ver historial en pila (LIFO)",
        "[8]  Resumen de bodega",
        "[9]  Generar orden de compra (stock <= 5)",
        "[10] Ver archivo de auditoria (.log)",
        "[11] Guardar y salir",
        "[12] Apoyo"
    };

    string ayudas[totalOpciones] = {
        "Muestra items y unidades por pasillo (A-1, B-1, C-1).",
        "Agrega un nuevo producto (valida campos obligatorios).",
        "Ordena por codigo, nombre, categoria o stock y pagina.",
        "Suma existencias a un codigo y guarda en archivo.",
        "Resta existencias validando que alcance el stock.",
        "Carga hasta 100,000 productos y mide tiempos vs BST.",
        "Muestra movimientos en orden LIFO (ultimo entra, primero sale).",
        "Resume valor en dinero, unidades y productos criticos.",
        "Crea un archivo TXT con productos de stock <= 5.",
        "Abre el registro guardado en sistema_auditoria.log.",
        "Guarda los datos cifrados con XOR y libera el BST.",
        "Muestra los companeros de apoyo, stickman y corazon."
    };

    int unidadesTotales = 0, criticos = 0;
    for (const auto& a : bodega) {
        unidadesTotales += a.cant;
        if (a.cant <= 5) criticos++;
    }

    while (true) {
        mostrarCabeceraVentana("Menu Principal", operadorActivo);

        cout << "    Nodos BST: " << CIAN << bodega.size() << RESET
            << "   |   Unidades: " << VERDE << unidadesTotales << RESET
            << "   |   Criticos (<=5): " << AMARILLO << criticos << RESET << "\n\n";

        for (int i = 0; i < totalOpciones; i++) {
            if (i == seleccion) {
                cout << "    " << FONDO_AZUL << BLANCO << NEGRITA << " >> " << setw(44) << left << opciones[i] << " << " << RESET << "\n";
            }
            else {
                cout << "    " << ATENUADO << "    " << setw(44) << left << opciones[i] << RESET << "\n";
            }
        }

        cout << "\n    " << CIAN << "Para que sirve: " << RESET << ayudas[seleccion] << "\n";
        cout << "\n  ------------------------------------------------------------------------------------------------------------\n";
        cout << "   " << CIAN << "[Flechas Arriba/Abajo]" << RESET << " Moverse   |   "
            << VERDE << "[Enter]" << RESET << " Seleccionar   |   "
            << AMARILLO << "[ESC]" << RESET << " Ir a Guardar y Salir\n" << flush;

        int tecla = _getch();
        if (tecla == 27) {
            reproducirSonido(3);
            return 11;
        }
        if (tecla == 224 || tecla == 0) {
            reproducirSonido(3);
            tecla = _getch();
            if (tecla == 72) {
                seleccion = (seleccion - 1 + totalOpciones) % totalOpciones;
            }
            else if (tecla == 80) {
                seleccion = (seleccion + 1) % totalOpciones;
            }
        }
        else if (tecla == 13) {
            reproducirSonido(1);
            return seleccion + 1;
        }
    }
}

int main() {
    srand((unsigned int)time(0));
    inicializarConsolaVentana();
    animacionBienvenidaInicial();

    string operadorActivo = "gerente";
    if (!pantallaLogin(operadorActivo)) return 0;

    vector<Articulo> bodega;
    NodoBST* raizBST = nullptr;
    cargarArchivo(bodega, raizBST);

    int opc = 0;
    do {
        opc = menuInteractivo(bodega, operadorActivo);
        switch (opc) {
        case 1: mostrarMapaPlantaBodega(bodega, operadorActivo); break;
        case 2: registrarArticulo(bodega, raizBST, operadorActivo); break;
        case 3: mostrarInventarioOrdenado(bodega, operadorActivo); break;
        case 4: moverStock(bodega, raizBST, true, operadorActivo); break;
        case 5: moverStock(bodega, raizBST, false, operadorActivo); break;
        case 6: moduloBenchmarkYArbol(bodega, raizBST, operadorActivo); break;
        case 7: mostrarPilaHistorial(operadorActivo); break;
        case 8: mostrarDashboardEjecutivo(bodega, operadorActivo); break;
        case 9: generarOrdenCompraAutomatica(bodega, operadorActivo); break;
        case 10: {
            mostrarCabeceraVentana("Bitacora de Auditoria (.log)", operadorActivo);
            ifstream logCheck("sistema_auditoria.log");
            if (!logCheck.good()) {
                cout << "    " << AMARILLO << "Aun no existe el archivo sistema_auditoria.log." << RESET << "\n";
            }
            else {
                logCheck.close();
                system("type sistema_auditoria.log");
            }
            pausar();
            break;
        }
        case 11:
            guardarArchivo(bodega);
            liberarBST(raizBST);
            registrarLog("CIERRE_SISTEMA", operadorActivo);
            cout << "\n    " << VERDE << "Datos guardados y memoria del arbol BST liberada." << RESET << "\n\n";
            return 0;
        case 12:
            mostrarSeccionApoyo(operadorActivo);
            break;
        }
    } while (opc != 11);

    return 0;
}
