// Inclusión de librerías necesarias
#include <SFML/Graphics.hpp>
#include <SFML/Audio/Music.hpp>
#include <iostream>
#include <vector>
#include <queue>
#include <algorithm>
#include <fstream>
#include <limits>
#include <string>
#include <map>
#include <random>
#include <thread>
#include <chrono>

using namespace sf;
using namespace std;

// Constantes para el tamaño de las celdas y la ventana
const int GRID_SIZE = 3;
int cellSize; // Se calculará dinámicamente
int windowSize = 900; // Tamaño reducido para mejor aspecto
Font fontArial("Pong-Game.otf"); // Fuente global

// Clase para representar un estado del puzzle
class EstadoPuzzle {
private:
    vector<vector<int>> tablero;
    vector<vector<int>> estadoObjetivo; // Ahora cada estado conoce su objetivo
    int espacioX, espacioY;
    int g, h, f;
    EstadoPuzzle* padre;
    string movimiento;

public:
    EstadoPuzzle(vector<vector<int>> tab, vector<vector<int>> objetivo, int g_val = 0, EstadoPuzzle* parent = nullptr, string move = "")
        : tablero(tab), estadoObjetivo(objetivo), g(g_val), padre(parent), movimiento(move) {
        calcularPosicionEspacio();
        calcularHeuristica();
        f = g + h;
    }

    // Destructor
    ~EstadoPuzzle() {
        // No eliminamos padre para evitar ciclos
    }

    // Encontrar la posición del espacio vacío (0)
    void calcularPosicionEspacio() {
        for (int i = 0; i < GRID_SIZE; i++) {
            for (int j = 0; j < GRID_SIZE; j++) {
                if (tablero[i][j] == 0) {
                    espacioX = i;
                    espacioY = j;
                    return;
                }
            }
        }
    }

    // Calcular heurística usando distancia Manhattan
    void calcularHeuristica() {
        h = 0;
        // Crear mapa de posiciones objetivo para búsqueda rápida
        map<int, pair<int, int>> posicionesObjetivo;
        for (int i = 0; i < GRID_SIZE; i++) {
            for (int j = 0; j < GRID_SIZE; j++) {
                posicionesObjetivo[estadoObjetivo[i][j]] = {i, j};
            }
        }
        
        for (int i = 0; i < GRID_SIZE; i++) {
            for (int j = 0; j < GRID_SIZE; j++) {
                int valor = tablero[i][j];
                if (valor != 0) {
                    auto posObj = posicionesObjetivo[valor];
                    h += abs(i - posObj.first) + abs(j - posObj.second);
                }
            }
        }
    }

    // Generar estados sucesores
    vector<EstadoPuzzle*> generarSucesores() {
        vector<EstadoPuzzle*> sucesores;
        int movimientos[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
        string nombresMovimientos[4] = {"ARRIBA", "ABAJO", "IZQUIERDA", "DERECHA"};

        for (int i = 0; i < 4; i++) {
            int nuevaX = espacioX + movimientos[i][0];
            int nuevaY = espacioY + movimientos[i][1];

            if (nuevaX >= 0 && nuevaX < GRID_SIZE && nuevaY >= 0 && nuevaY < GRID_SIZE) {
                vector<vector<int>> nuevoTablero = tablero;
                swap(nuevoTablero[espacioX][espacioY], nuevoTablero[nuevaX][nuevaY]);
                sucesores.push_back(new EstadoPuzzle(nuevoTablero, estadoObjetivo, g + 1, this, nombresMovimientos[i]));
            }
        }
        return sucesores;
    }

    // Getters
    vector<vector<int>> getTablero() const { return tablero; }
    vector<vector<int>> getObjetivo() const { return estadoObjetivo; }
    int getG() const { return g; }
    int getH() const { return h; }
    int getF() const { return f; }
    EstadoPuzzle* getPadre() const { return padre; }
    string getMovimiento() const { return movimiento; }
    pair<int, int> getPosicionEspacio() const { return {espacioX, espacioY}; }

    // Operador de comparación para usar en priority_queue
    bool operator>(const EstadoPuzzle& other) const {
        return f > other.f;
    }

    // Convertir a string para comparación
    string toString() const {
        string result;
        for (const auto& fila : tablero) {
            for (int valor : fila) {
                result += to_string(valor) + ",";
            }
        }
        return result;
    }
};

// Functor para comparar punteros en priority_queue
struct CompararEstadoPuzzle {
    bool operator()(EstadoPuzzle* a, EstadoPuzzle* b) {
        return a->getF() > b->getF();
    }
};

// Clase para manejar el juego del 8-puzzle
class JuegoPuzzle {
private:
    vector<vector<int>> tableroActual;
    vector<vector<int>> estadoObjetivo;
    vector<EstadoPuzzle*> solucion;
    int movimientosRealizados;
    string jugadorActual;

public:
    JuegoPuzzle() : movimientosRealizados(0), jugadorActual("Anonimo") {
        // Estado objetivo por defecto
        estadoObjetivo = {{1, 2, 3}, {4, 5, 6}, {7, 8, 0}};
        // Iniciar con tablero mezclado
        mezclarTablero(500);
    }

    // Destructor
    ~JuegoPuzzle() {
        // Limpiar solución
        for (auto estado : solucion) {
            delete estado;
        }
        solucion.clear();
    }

    // Mezclar el tablero
    void mezclarTablero(int mezclas = 500) {
        // Comenzar desde el estado objetivo y mezclar
        tableroActual = estadoObjetivo;
        random_device rd;
        mt19937 gen(rd());
        
        int x = 2, y = 2; // Posición inicial del espacio vacío
        
        for (int i = 0; i < mezclas; i++) {
            vector<pair<int, int>> movimientosPosibles;
            int mov[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
            
            for (int j = 0; j < 4; j++) {
                int nx = x + mov[j][0];
                int ny = y + mov[j][1];
                if (nx >= 0 && nx < GRID_SIZE && ny >= 0 && ny < GRID_SIZE) {
                    movimientosPosibles.push_back({nx, ny});
                }
            }
            
            if (!movimientosPosibles.empty()) {
                uniform_int_distribution<> dis(0, movimientosPosibles.size() - 1);
                auto movimiento = movimientosPosibles[dis(gen)];
                swap(tableroActual[x][y], tableroActual[movimiento.first][movimiento.second]);
                x = movimiento.first;
                y = movimiento.second;
            }
        }
        movimientosRealizados = 0;
    }

    // Configurar estado inicial personalizado
    bool configurarEstadoInicial(const vector<vector<int>>& nuevoInicio) {
        // Validar que el estado inicial es válido
        if (nuevoInicio.size() != GRID_SIZE) return false;
        for (const auto& fila : nuevoInicio) {
            if (fila.size() != GRID_SIZE) return false;
        }
        
        // Verificar que contiene todos los números 0-8 exactamente una vez
        vector<bool> numeros(9, false);
        for (const auto& fila : nuevoInicio) {
            for (int num : fila) {
                if (num < 0 || num > 8) return false;
                if (numeros[num]) return false; // Número repetido
                numeros[num] = true;
            }
        }
        for (bool presente : numeros) {
            if (!presente) return false; // Falta algún número
        }
        
        tableroActual = nuevoInicio;
        movimientosRealizados = 0;
        return true;
    }

    // Configurar estado objetivo personalizado
    bool configurarEstadoObjetivo(const vector<vector<int>>& nuevoObjetivo) {
        // Validar que el estado objetivo es válido
        if (nuevoObjetivo.size() != GRID_SIZE) return false;
        for (const auto& fila : nuevoObjetivo) {
            if (fila.size() != GRID_SIZE) return false;
        }
        
        // Verificar que contiene todos los números 0-8 exactamente una vez
        vector<bool> numeros(9, false);
        for (const auto& fila : nuevoObjetivo) {
            for (int num : fila) {
                if (num < 0 || num > 8) return false;
                if (numeros[num]) return false; // Número repetido
                numeros[num] = true;
            }
        }
        for (bool presente : numeros) {
            if (!presente) return false; // Falta algún número
        }
        
        estadoObjetivo = nuevoObjetivo;
        return true;
    }

    // Mover pieza
    bool moverPieza(int x, int y) {
        auto posEspacio = obtenerPosicionEspacio();
        int espacioX = posEspacio.first;
        int espacioY = posEspacio.second;
        
        // Verificar si la pieza clickeada es adyacente al espacio vacío
        if ((abs(x - espacioX) == 1 && y == espacioY) || (abs(y - espacioY) == 1 && x == espacioX)) {
            swap(tableroActual[x][y], tableroActual[espacioX][espacioY]);
            movimientosRealizados++;
            return true;
        }
        return false;
    }

    // Resolver usando A*
    bool resolverPuzzle() {
        // Limpiar solución anterior
        for (auto estado : solucion) {
            delete estado;
        }
        solucion.clear();

        EstadoPuzzle* estadoInicial = new EstadoPuzzle(tableroActual, estadoObjetivo);
        priority_queue<EstadoPuzzle*, vector<EstadoPuzzle*>, CompararEstadoPuzzle> openList;
        map<string, bool> closedList;
        
        openList.push(estadoInicial);
        
        while (!openList.empty()) {
            EstadoPuzzle* estadoActual = openList.top();
            openList.pop();
            
            if (estadoActual->getH() == 0) {
                // Reconstruir solución
                EstadoPuzzle* temp = estadoActual;
                while (temp != nullptr) {
                    solucion.insert(solucion.begin(), temp);
                    temp = temp->getPadre();
                }
                return true;
            }
            
            closedList[estadoActual->toString()] = true;
            
            auto sucesores = estadoActual->generarSucesores();
            for (auto sucesor : sucesores) {
                if (closedList.find(sucesor->toString()) == closedList.end()) {
                    openList.push(sucesor);
                } else {
                    delete sucesor; // Liberar memoria si no se usa
                }
            }
        }
        
        // Limpiar memoria si no se encontró solución
        delete estadoInicial;
        return false;
    }

    // Sugerir movimiento
    string sugerirMovimiento() {
        if (resolverPuzzle() && solucion.size() > 1) {
            return solucion[1]->getMovimiento();
        }
        return "No se pudo encontrar sugerencia";
    }

    // Verificar si el puzzle está resuelto
    bool estaResuelto() const {
        return tableroActual == estadoObjetivo;
    }

    // Getters
    vector<vector<int>> getTableroActual() const { return tableroActual; }
    vector<vector<int>> getEstadoObjetivo() const { return estadoObjetivo; }
    int getMovimientosRealizados() const { return movimientosRealizados; }
    vector<EstadoPuzzle*> getSolucion() const { return solucion; }
    string getJugadorActual() const { return jugadorActual; }
    
    // Setters
    void setJugadorActual(const string& jugador) { jugadorActual = jugador; }
    void setTableroActual(const vector<vector<int>>& tablero) { tableroActual = tablero; }

    // Obtener posición del espacio vacío
    pair<int, int> obtenerPosicionEspacio() const {
        for (int i = 0; i < GRID_SIZE; i++) {
            for (int j = 0; j < GRID_SIZE; j++) {
                if (tableroActual[i][j] == 0) {
                    return {i, j};
                }
            }
        }
        return {-1, -1};
    }
};

// Clase para manejar puntuaciones
class ManejadorPuntuaciones {
private:
    string archivoPuntuaciones;

public:
    ManejadorPuntuaciones(const string& archivo = "puntuaciones.txt") : archivoPuntuaciones(archivo) {}

    void guardarPuntuacion(const string& jugador, int puntuacion) {
        ofstream archivo(archivoPuntuaciones, ios::app);
        if (archivo.is_open()) {
            time_t ahora = time(nullptr);
            archivo << jugador << "," << puntuacion << "," << ctime(&ahora);
            archivo.close();
        }
    }

    vector<tuple<string, int, string>> cargarPuntuaciones() {
        vector<tuple<string, int, string>> puntuaciones;
        ifstream archivo(archivoPuntuaciones);
        if (archivo.is_open()) {
            string linea;
            while (getline(archivo, linea)) {
                size_t pos1 = linea.find(',');
                size_t pos2 = linea.find(',', pos1 + 1);
                if (pos1 != string::npos && pos2 != string::npos) {
                    string jugador = linea.substr(0, pos1);
                    int puntuacion = stoi(linea.substr(pos1 + 1, pos2 - pos1 - 1));
                    string fecha = linea.substr(pos2 + 1);
                    puntuaciones.emplace_back(jugador, puntuacion, fecha);
                }
            }
            archivo.close();
        }
        return puntuaciones;
    }

    vector<tuple<string, int, string>> obtenerPuntuacionesOrdenadas() {
        auto puntuaciones = cargarPuntuaciones();
        sort(puntuaciones.begin(), puntuaciones.end(), 
             [](const auto& a, const auto& b) { return get<1>(a) > get<1>(b); });
        return puntuaciones;
    }
};

// Función para mostrar un tablero en consola
void mostrarTableroEnConsola(const vector<vector<int>>& tablero, const string& titulo) {
    cout << titulo << ":" << endl;
    for (const auto& fila : tablero) {
        for (int valor : fila) {
            if (valor == 0) {
                cout << "  ";
            } else {
                cout << valor << " ";
            }
        }
        cout << endl;
    }
    cout << endl;
}

// Función para que el usuario configure un tablero manualmente
vector<vector<int>> configurarTableroManual(const string& tipo) {
    vector<vector<int>> tablero(GRID_SIZE, vector<int>(GRID_SIZE));
    
    cout << "\n=== CONFIGURAR " << tipo << " ===" << endl;
    cout << "Ingresa los numeros fila por fila (0 para espacio vacio):" << endl;
    cout << "Ejemplo para fila 1: 1 2 3" << endl;
    
    for (int i = 0; i < GRID_SIZE; i++) {
        cout << "Fila " << (i + 1) << ": ";
        for (int j = 0; j < GRID_SIZE; j++) {
            while (!(cin >> tablero[i][j])) {
                cout << "Entrada invalida. Ingresa un numero: ";
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
            }
        }
    }
    
    mostrarTableroEnConsola(tablero, tipo + " configurado");
    return tablero;
}

int main() {
    // Configuración inicial en terminal
    string nombreJugador;
    int modoJuego;
    
    cout << endl;
    cout << "=== BIENVENIDO AL 8-PUZZLE GAME ===" << endl;
    cout << "Ingresa tu nombre: ";
    getline(cin, nombreJugador);
    
    cout << "\nSelecciona el modo de juego:" << endl;
    cout << "1. Modo Manual (Tu mueves las piezas)" << endl;
    cout << "2. Modo Inteligente (El programa resuelve)" << endl;
    cout << "Opcion: ";
    cin >> modoJuego;
    
    // Validar entrada
    while (modoJuego != 1 && modoJuego != 2) {
        cout << "Opcion invalida. Ingresa 1 o 2: ";
        cin >> modoJuego;
    }
    
    bool modoManual = (modoJuego == 1);
    
    // Inicializar juego
    JuegoPuzzle juego;
    juego.setJugadorActual(nombreJugador);
    ManejadorPuntuaciones manejadorPuntuaciones;
    
    // CONFIGURACION ESPECIAL PARA MODO INTELIGENTE
    if (!modoManual) {
        cout << "\n=== CONFIGURACION MODO INTELIGENTE ===" << endl;
        
        // Configurar estado inicial
        cout << "\nDeseas configurar un estado inicial personalizado? (s/n): ";
        char opcion;
        cin >> opcion;
        if (opcion == 's' || opcion == 'S') {
            auto estadoInicial = configurarTableroManual("ESTADO INICIAL");
            if (!juego.configurarEstadoInicial(estadoInicial)) {
                cout << "Estado inicial invalido. Usando estado por defecto." << endl;
                juego.mezclarTablero(500);
            }
        } else {
            juego.mezclarTablero(500);
        }
        
        // Configurar estado objetivo
        cout << "\nDeseas configurar un estado objetivo personalizado? (s/n): ";
        cin >> opcion;
        if (opcion == 's' || opcion == 'S') {
            auto estadoObjetivo = configurarTableroManual("ESTADO OBJETIVO");
            if (!juego.configurarEstadoObjetivo(estadoObjetivo)) {
                cout << "Estado objetivo invalido. Usando objetivo por defecto." << endl;
            }
        }
        
        // Mostrar configuración final
        cout << "\n=== CONFIGURACIÓN FINAL ===" << endl;
        mostrarTableroEnConsola(juego.getTableroActual(), "Estado inicial");
        mostrarTableroEnConsola(juego.getEstadoObjetivo(), "Estado objetivo");
    } else {
        // Modo manual - solo mezclar
        juego.mezclarTablero(500);
    }
    
    cout << "\nIniciando juego..." << endl;
    cout << "Jugador: " << nombreJugador << endl;
    cout << "Modo: " << (modoManual ? "Manual" : "Inteligente") << endl;
    cout << "\nControles:" << endl;
    cout << "M - Cambiar modo" << endl;
    cout << "N - Nuevo juego" << endl;
    cout << "S - Sugerir movimiento (modo manual)" << endl;
    cout << "R - Resolver (modo inteligente)" << endl;
    cout << "P - Mostrar puntuaciones en consola" << endl;
    cout << "ESC - Salir" << endl;

    // Calcular tamaño de celdas para que el tablero ocupe toda la ventana
    cellSize = windowSize / GRID_SIZE;
    
    RenderWindow window(VideoMode({windowSize, windowSize + 80}), "8-Puzzle Game", Style::Close);

    Music musicaFondo;
    if (musicaFondo.openFromFile("music.mp3")) {
        musicaFondo.setLooping(true);
        musicaFondo.play();
    }

    // Agregar icono
    auto image = Image{};
    if (!image.loadFromFile("fondo.png")){
        cerr << "No se pudo cargar la imagen del icono." << endl;
    }
    window.setIcon(image.getSize(), image.getPixelsPtr());

    // Variables de control
    bool mostrandoSolucion = false;
    int pasoActualSolucion = 0;
    string mensaje = modoManual ? "Modo Manual - Click en las piezas para mover" : "Modo Inteligente - Presiona R para resolver";

    // Bucle principal
    while (window.isOpen()) {
        // Procesar eventos
        while (auto event = window.pollEvent()) {
            if (event->is<Event::Closed>()) {
                window.close();
            }

            if (const auto* keyEvent = event->getIf<Event::KeyPressed>()) {
                if (keyEvent->scancode == Keyboard::Scancode::Escape) {
                    window.close();
                }
                else if (keyEvent->scancode == Keyboard::Scancode::M) {
                    modoManual = !modoManual;
                    mensaje = modoManual ? "Modo Manual - Click en las piezas para mover" : "Modo Inteligente - Presiona R para resolver";
                    mostrandoSolucion = false;
                }
                else if (keyEvent->scancode == Keyboard::Scancode::N) {
                    if (modoManual) {
                        juego.mezclarTablero();
                    } else {
                        // En modo inteligente, preguntar si reconfigurar
                        cout << "\nReconfigurar modo inteligente? (s/n): ";
                        char opcion;
                        cin >> opcion;
                        if (opcion == 's' || opcion == 'S') {
                            auto estadoInicial = configurarTableroManual("NUEVO ESTADO INICIAL");
                            if (!juego.configurarEstadoInicial(estadoInicial)) {
                                cout << "Estado inicial invalido. Usando estado por defecto." << endl;
                                juego.mezclarTablero(500);
                            }
                            
                            cout << "¿Configurar nuevo estado objetivo? (s/n): ";
                            cin >> opcion;
                            if (opcion == 's' || opcion == 'S') {
                                auto estadoObjetivo = configurarTableroManual("NUEVO ESTADO OBJETIVO");
                                if (!juego.configurarEstadoObjetivo(estadoObjetivo)) {
                                    cout << "Estado objetivo invalido. Usando objetivo por defecto." << endl;
                                }
                            }
                        } else {
                            juego.mezclarTablero(500);
                        }
                    }
                    mostrandoSolucion = false;
                    mensaje = "Nuevo juego generado - " + string(modoManual ? "Modo Manual" : "Modo Inteligente");
                }
                else if (keyEvent->scancode == Keyboard::Scancode::S && modoManual) {
                    string sugerencia = juego.sugerirMovimiento();
                    mensaje = "Sugerencia: Mover " + sugerencia;
                }
                else if (keyEvent->scancode == Keyboard::Scancode::R && !modoManual) {
                    cout << "Resolviendo puzzle..." << endl;
                    if (juego.resolverPuzzle()) {
                        mostrandoSolucion = true;
                        pasoActualSolucion = 0;
                        mensaje = "Mostrando solucion paso a paso";
                        cout << "Solucion encontrada! Mostrando..." << endl;
                    } else {
                        mensaje = "No se encontro solucion";
                        cout << "No se pudo encontrar solucion para esta configuracion." << endl;
                    }
                }
                else if (keyEvent->scancode == Keyboard::Scancode::P) {
                    auto puntuaciones = manejadorPuntuaciones.obtenerPuntuacionesOrdenadas();
                    cout << "\n=== MEJORES PUNTAJES ===" << endl;
                    for (const auto& puntuacion : puntuaciones) {
                        cout << get<0>(puntuacion) << ": " << get<1>(puntuacion) << " movimientos - " << get<2>(puntuacion);
                    }
                    cout << "========================" << endl;
                }
            }

            if (const auto* mouseEvent = event->getIf<Event::MouseButtonPressed>()) {
                if (mouseEvent->button == Mouse::Button::Left && modoManual) {
                    Vector2i mousePos = Mouse::getPosition(window);
                    int x = mousePos.y / cellSize;
                    int y = mousePos.x / cellSize;
                    
                    if (x >= 0 && x < GRID_SIZE && y >= 0 && y < GRID_SIZE) {
                        if (juego.moverPieza(x, y)) {
                            mensaje = "Movimiento realizado";
                            if (juego.estaResuelto()) {
                                mensaje = "Puzzle resuelto! Felicidades " + nombreJugador + "!";
                                manejadorPuntuaciones.guardarPuntuacion(
                                    juego.getJugadorActual(), 
                                    juego.getMovimientosRealizados()
                                );
                                cout << "Felicidades! Puzzle resuelto en " << juego.getMovimientosRealizados() << " movimientos." << endl;
                            }
                        } else {
                            mensaje = "Movimiento no valido";
                        }
                    }
                }
            }
        }

        // Avanzar en la solución automática
        if (mostrandoSolucion && !modoManual) {
            auto solucion = juego.getSolucion();
            if (pasoActualSolucion < solucion.size()) {
                juego.setTableroActual(solucion[pasoActualSolucion]->getTablero());
                pasoActualSolucion++;
                this_thread::sleep_for(chrono::milliseconds(500));
            } else {
                mostrandoSolucion = false;
                if (juego.estaResuelto()) {
                    mensaje = "Solucion completada";
                }
            }
        }

        // Dibujar
        window.clear(Color::White);

        // Dibujar tablero con nuevo diseño
        auto tablero = juego.getTableroActual();
        for (int i = 0; i < GRID_SIZE; i++) {
            for (int j = 0; j < GRID_SIZE; j++) {
                RectangleShape cell(Vector2f(cellSize - 4, cellSize - 4));
                cell.setPosition(Vector2f(static_cast<float>(j * cellSize + 2), static_cast<float>(i * cellSize + 2)));
                
                // Colores similares a la imagen proporcionada
                if (tablero[i][j] != 0) {
                    cell.setFillColor(Color(255, 255, 200)); // Fondo amarillo claro para piezas
                } else {
                    cell.setFillColor(Color(240, 240, 240)); // Fondo gris para espacio vacío
                }
                
                cell.setOutlineThickness(2);
                cell.setOutlineColor(Color(100, 100, 100)); // Borde gris
                
                window.draw(cell);

                // Dibujar números (excepto el espacio vacío)
                if (tablero[i][j] != 0) {
                    Text text(fontArial);
                    text.setFont(fontArial);
                    text.setString(to_string(tablero[i][j]));
                    text.setCharacterSize(cellSize / 2); // Texto más grande
                    text.setFillColor(Color::Black);
                    text.setStyle(Text::Bold);

                    // Centrar mejor el texto
                    FloatRect textBounds = text.getLocalBounds();
                    float charHeight = static_cast<float>(text.getCharacterSize());
                    text.setPosition(
                        Vector2f(
                            j * cellSize + (cellSize - textBounds.size.x) / 2.f - textBounds.position.x,
                            i * cellSize + (cellSize - charHeight) / 2.f - textBounds.position.y - 5.f));
                    window.draw(text);
                }
            }
        }

        // Dibujar información en la parte inferior (más compacto)
        RectangleShape panelInfo(Vector2f(windowSize, 80));
        panelInfo.setPosition(Vector2f(0.f, static_cast<float>(windowSize)));
        panelInfo.setFillColor(Color(50, 50, 50)); // Color de fondo gris
        window.draw(panelInfo);

        Text infoText(fontArial);
        infoText.setFont(fontArial);
        infoText.setString(mensaje);
        infoText.setCharacterSize(18);
        infoText.setFillColor(Color::White);
        infoText.setPosition(Vector2f(10.f, windowSize + 5.f));
        window.draw(infoText);

        Text movText(fontArial);
        movText.setFont(fontArial);
        movText.setString("Movimientos: " + to_string(juego.getMovimientosRealizados()));
        movText.setCharacterSize(16);
        movText.setFillColor(Color::White);
        movText.setPosition(Vector2f(10.f, windowSize + 30.f));
        window.draw(movText);

        Text modText(fontArial);
        modText.setFont(fontArial);
        modText.setString("Modo: " + string(modoManual ? "Manual" : "Inteligente") + " (M para cambiar)");
        modText.setCharacterSize(16);
        modText.setFillColor(Color::White);
        modText.setPosition(Vector2f(10.f, windowSize + 50.f));
        window.draw(modText);

        Text jugadorText(fontArial);
        jugadorText.setFont(fontArial);
        jugadorText.setString("Jugador: " + nombreJugador);
        jugadorText.setCharacterSize(16);
        jugadorText.setFillColor(Color::White);
        jugadorText.setPosition(Vector2f(windowSize - 200.f, windowSize + 30.f));
        window.draw(jugadorText);

        window.display();
    }

    return 0;
}