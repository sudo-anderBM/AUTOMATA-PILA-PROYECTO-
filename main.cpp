// Simulador de automata de pila - Palindromos pares sobre {a,b}
// Interfaz: raylib (>= 4.2)
#include "raylib.h"

#include <string>
#include <vector>

// ==========================================
// 1. LOGICA DEL AUTOMATA (sin cambios respecto a la version de B)
// ==========================================

struct Paso
{
    std::string estado;   // q0, q1 o q2
    std::string porLeer;  // resto de la cadena ("e" si vacio)
    std::string pila;     // tope a la izquierda, fondo "Z"
};

struct Evaluacion
{
    bool aceptada = false;
    std::vector<Paso> pasos;
};

static std::string restante(const std::string& cadena, int posicion)
{
    if (posicion >= static_cast<int>(cadena.size()))
        return "e";
    return cadena.substr(posicion);
}

static Evaluacion evaluarCadena(const std::string& cadena)
{
    Evaluacion ev;
    ev.pasos.push_back({"q0", restante(cadena, 0), "Z"});

    std::string pila = "Z";
    const int mitad = static_cast<int>(cadena.size()) / 2;

    // q0: apila la primera mitad
    for (int i = 0; i < mitad; i++)
    {
        pila = cadena[i] + pila;
        ev.pasos.push_back({"q0", restante(cadena, i + 1), pila});
    }

    // transicion e,e -> q1
    ev.pasos.push_back({"q1", restante(cadena, mitad), pila});

    // q1: compara con el tope y desapila
    for (int i = mitad; i < static_cast<int>(cadena.size()); i++)
    {
        if (pila.size() <= 1 || pila.front() != cadena[i])
            return ev;  // rechazada: se conservan los pasos hasta aqui
        pila.erase(0, 1);
        ev.pasos.push_back({"q1", restante(cadena, i + 1), pila});
    }

    // q2: acepta si la pila quedo solo con Z
    if (pila == "Z")
    {
        ev.pasos.push_back({"q2", "e", pila});
        ev.aceptada = true;
    }
    return ev;
}

// ==========================================
// 2. UTILIDADES DE INTERFAZ
// ==========================================

static const int FILAS_VISIBLES = 13;
static const int MAX_CADENA = 16;  // cabe en las columnas de la tabla

static bool botonPresionado(Rectangle boton)
{
    return CheckCollisionPointRec(GetMousePosition(), boton) &&
           IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

static void dibujarBoton(Rectangle r, const char* texto, Color fondo, Color letra, int tam)
{
    DrawRectangleRounded(r, 0.15f, 8, fondo);
    const int w = MeasureText(texto, tam);
    DrawText(texto, static_cast<int>(r.x + (r.width - w) / 2),
             static_cast<int>(r.y + (r.height - tam) / 2), tam, letra);
}

static void dibujarFlecha(Vector2 inicio, Vector2 fin, Color color)
{
    DrawLineEx(inicio, fin, 2.0f, color);
    const float t = 8.0f;
    DrawTriangle(fin, {fin.x - t, fin.y - t / 2}, {fin.x - t, fin.y + t / 2}, color);
}

// estadoActual: "q0", "q1", "q2" o "" si no hay evaluacion en curso
static void dibujarDiagrama(const std::string& estadoActual)
{
    DrawText("Diagrama del automata", 25, 82, 24, DARKBLUE);

    const Vector2 q0 = {120, 310};
    const Vector2 q1 = {275, 310};
    const Vector2 q2 = {430, 310};

    const Color colBase = SKYBLUE;
    const Color colAcep = GREEN;
    const Color colActual = ORANGE;

    auto estado = [&](Vector2 c, const char* nombre, Color base, bool doble)
    {
        const bool activo = (estadoActual == nombre);
        DrawCircleV(c, 42, activo ? colActual : base);
        DrawCircleLines(static_cast<int>(c.x), static_cast<int>(c.y), 42, BLACK);
        if (doble)
            DrawCircleLines(static_cast<int>(c.x), static_cast<int>(c.y), 35, BLACK);
        if (activo)
            DrawCircleLines(static_cast<int>(c.x), static_cast<int>(c.y), 44, RED);
        DrawText(nombre, static_cast<int>(c.x) - 13, static_cast<int>(c.y) - 10, 22, BLACK);
    };

    estado(q0, "q0", colBase, false);
    estado(q1, "q1", colBase, false);
    estado(q2, "q2", colAcep, true);

    dibujarFlecha({40, 310}, {77, 310}, BLACK);
    dibujarFlecha({162, 310}, {233, 310}, BLACK);
    dibujarFlecha({317, 310}, {388, 310}, BLACK);

    DrawText("a/aZ, b/bZ", 62, 245, 17, DARKBLUE);
    DrawText("e/e", 198, 285, 17, DARKBLUE);
    DrawText("a/a, b/b", 325, 245, 17, DARKBLUE);
    DrawText("e/Z", 342, 285, 17, DARKBLUE);

    DrawText("q0: guardar la primera mitad", 30, 410, 18, DARKGRAY);
    DrawText("q1: comparar y sacar de la pila", 30, 440, 18, DARKGRAY);
    DrawText("q2: aceptar", 30, 470, 18, DARKGRAY);
    DrawRectangle(30, 505, 16, 16, ORANGE);
    DrawText("Estado actual", 55, 503, 18, DARKGRAY);
}

// Muestra las filas 0..pasoActual (tabla que crece paso a paso)
static void dibujarTabla(const std::vector<Paso>& pasos, int pasoActual, int desplazamiento)
{
    const int x = 500, y = 245, ancho = 470, altoFila = 28;
    const int visibles = pasoActual + 1;

    DrawText("Tabla de transiciones", x, 205, 24, DARKBLUE);
    DrawRectangle(x, y, ancho, altoFila, DARKBLUE);
    DrawText("Estado", x + 12, y + 6, 18, WHITE);
    DrawText("Por leer", x + 115, y + 6, 18, WHITE);
    DrawText("Pila", x + 285, y + 6, 18, WHITE);

    for (int fila = 0; fila < FILAS_VISIBLES; fila++)
    {
        const int indice = fila + desplazamiento;
        const int filaY = y + altoFila * (fila + 1);

        Color fondo = (fila % 2 == 0) ? Color{235, 242, 250, 255} : Color{250, 250, 250, 255};
        if (indice == pasoActual)
            fondo = Color{255, 224, 160, 255};  // fila actual resaltada

        DrawRectangle(x, filaY, ancho, altoFila, fondo);
        DrawRectangleLines(x, filaY, ancho, altoFila, LIGHTGRAY);

        if (indice >= visibles || indice >= static_cast<int>(pasos.size()))
            continue;

        const Paso& p = pasos[indice];
        DrawText(p.estado.c_str(), x + 12, filaY + 5, 18, BLACK);
        DrawText(p.porLeer.c_str(), x + 115, filaY + 5, 18, BLACK);
        DrawText(p.pila.c_str(), x + 285, filaY + 5, 18, BLACK);
    }

    if (visibles > FILAS_VISIBLES)
        DrawText("Rueda del mouse sobre la tabla para ver mas pasos.",
                 x, y + altoFila * (FILAS_VISIBLES + 1) + 4, 14, DARKGRAY);
}

// ==========================================
// 3. PROGRAMA PRINCIPAL
// ==========================================

int main()
{
    InitWindow(1000, 700, "Automata de pila - Palindromos pares");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);  // evita cerrar con ESC por accidente; se usa SALIR

    const Rectangle cuadroEntrada = {500, 105, 300, 42};
    const Rectangle botonEvaluar = {815, 105, 155, 42};
    const Rectangle botonLimpiar = {815, 155, 155, 36};
    const Rectangle botonSiguiente = {500, 155, 170, 36};
    const Rectangle botonTodo = {680, 155, 120, 36};
    const Rectangle botonSalir = {815, 650, 155, 36};
    const Rectangle areaTabla = {500, 245, 470, 392};

    char cadenaTexto[MAX_CADENA + 1] = "";
    int longitud = 0;
    bool editandoEntrada = false;
    bool seEvaluo = false;
    int pasoActual = 0;
    int desplazamiento = 0;
    Evaluacion evaluacion;

    auto ajustarScroll = [&](bool seguirUltimo)
    {
        const int total = pasoActual + 1;
        const int maximo = total > FILAS_VISIBLES ? total - FILAS_VISIBLES : 0;
        if (seguirUltimo) desplazamiento = maximo;
        if (desplazamiento < 0) desplazamiento = 0;
        if (desplazamiento > maximo) desplazamiento = maximo;
    };

    while (!WindowShouldClose())
    {
        // ---------- eventos ----------
        if (botonPresionado(cuadroEntrada))
            editandoEntrada = true;
        else if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            editandoEntrada = false;

        if (editandoEntrada)
        {
            int c = GetCharPressed();
            while (c > 0)
            {
                if ((c == 'a' || c == 'b') && longitud < MAX_CADENA)
                {
                    cadenaTexto[longitud++] = static_cast<char>(c);
                    cadenaTexto[longitud] = '\0';
                }
                c = GetCharPressed();
            }
            if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && longitud > 0)
                cadenaTexto[--longitud] = '\0';
        }

        if (botonPresionado(botonEvaluar) || (editandoEntrada && IsKeyPressed(KEY_ENTER)))
        {
            evaluacion = evaluarCadena(cadenaTexto);
            seEvaluo = true;
            pasoActual = 0;
            desplazamiento = 0;
        }

        if (botonPresionado(botonLimpiar))
        {
            cadenaTexto[0] = '\0';
            longitud = 0;
            seEvaluo = false;
            evaluacion = Evaluacion{};
            pasoActual = 0;
            desplazamiento = 0;
            editandoEntrada = true;
        }

        const int ultimo = static_cast<int>(evaluacion.pasos.size()) - 1;

        if (seEvaluo && botonPresionado(botonSiguiente) && pasoActual < ultimo)
        {
            pasoActual++;
            ajustarScroll(true);
        }
        if (seEvaluo && botonPresionado(botonTodo))
        {
            pasoActual = ultimo;
            ajustarScroll(true);
        }

        if (botonPresionado(botonSalir))
            break;

        if (seEvaluo && CheckCollisionPointRec(GetMousePosition(), areaTabla))
        {
            desplazamiento -= static_cast<int>(GetMouseWheelMove());
            ajustarScroll(false);
        }

        const bool terminado = seEvaluo && pasoActual == ultimo;
        const std::string estadoActual = seEvaluo ? evaluacion.pasos[pasoActual].estado : "";

        // ---------- dibujo ----------
        BeginDrawing();
        ClearBackground(RAYWHITE);

        DrawText("Simulador de automata de pila", 25, 25, 30, DARKBLUE);
        DrawText("Lenguaje: palindromos pares sobre {a,b}", 25, 55, 18, DARKGRAY);

        dibujarDiagrama(estadoActual);

        DrawText("Escribe una cadena (solo a y b):", 500, 75, 20, BLACK);
        DrawRectangleRounded(cuadroEntrada, 0.15f, 8, WHITE);
        DrawRectangleLinesEx(cuadroEntrada, editandoEntrada ? 3.0f : 1.0f,
                             editandoEntrada ? DARKBLUE : GRAY);
        DrawText(cadenaTexto, static_cast<int>(cuadroEntrada.x) + 10,
                 static_cast<int>(cuadroEntrada.y) + 10, 20, BLACK);

        dibujarBoton(botonEvaluar, "EVALUAR", DARKBLUE, WHITE, 18);
        dibujarBoton(botonLimpiar, "LIMPIAR", GOLD, BLACK, 18);
        dibujarBoton(botonSiguiente, "SIGUIENTE PASO",
                     (seEvaluo && !terminado) ? DARKGREEN : LIGHTGRAY, WHITE, 18);
        dibujarBoton(botonTodo, "VER TODO", (seEvaluo && !terminado) ? PURPLE : LIGHTGRAY,
                     WHITE, 18);

        if (seEvaluo)
        {
            dibujarTabla(evaluacion.pasos, pasoActual, desplazamiento);
            if (terminado)
            {
                DrawText(evaluacion.aceptada ? "Cadena aceptada" : "Cadena rechazada", 500, 660, 24,
                         evaluacion.aceptada ? DARKGREEN : RED);
            }
        }
        else
        {
            DrawText("La tabla aparecera despues de evaluar.", 500, 280, 20, DARKGRAY);
        }

        dibujarBoton(botonSalir, "SALIR", MAROON, WHITE, 18);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
