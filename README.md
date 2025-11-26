8-Puzzle Game 🧩
Una implementación moderna del clásico juego 8-Puzzle con inteligencia artificial, desarrollado en C++ usando SFML para la interfaz gráfica.

✨ Características Principales
🎮 Dos Modos de Juego
- Modo Manual: Controla las piezas directamente con el mouse
- Modo Inteligente: El algoritmo A* resuelve el puzzle automáticamente

🤖 Algoritmo de Inteligencia Artificial
* Implementación del algoritmo A* con heurística de Distancia Manhattan
* Solución óptima garantizada (mínimo número de movimientos)
* Sugerencias inteligentes en tiempo real

⚙️ Personalización Completa
* Configuración de estado inicial personalizado
* Definición de estado objetivo personalizado
* Validación automática de estados válidos

📊 Sistema de Puntuaciones
* Ranking persistente de jugadores
* Guardado automático en archivo de texto
* Ordenamiento por menor número de movimientos

🧠 Algoritmo A*
Implementación
f(n) = g(n) + h(n)
g(n): Costo real desde el inicio (número de movimientos)
h(n): Heurística de Distancia Manhattan

Estructuras: Priority Queue + Hash Map para eficiencia

📁Características
- Óptimo: Encuentra la solución con menos movimientos
- Completo: Siempre encuentra solución si existe
- Eficiente: Heurística admisible y consistente

📁 Estructura del Código
Clases Principales
* EstadoPuzzle: Representa un estado del tablero y su heurística
* JuegoPuzzle: Maneja la lógica principal del juego
* ManejadorPuntuaciones: Gestión de archivos de puntuaciones
