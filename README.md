# Graphonaut

**Graphonaut** es una aplicación de graficación matemática interactiva construida desde cero en **C++** y **OpenGL**. Permite interpretar expresiones matemáticas en tiempo real y renderizarlas de forma fluida, combinando gráficos por computadora, cálculo numérico y optimización de rendimiento.

---

## Historia y Propósito Educativo

Este proyecto nació hace algunos años con un objetivo muy claro: **aprender C++ a profundidad** enfrentándome a un problema real y visualmente desafiante. Fue desarrollado en una etapa en la que la programación asistida por inteligencia artificial aún no era el estándar cotidiano, por lo que la gran mayoría de la arquitectura, la lógica matemática, la gestión de memoria y la integración con OpenGL fueron investigadas, depuradas y escritas **completamente a mano**.

Más que una simple calculadora gráfica, **Graphonaut** representa un ejercicio práctico sobre cómo conectar conceptos fundamentales de la ingeniería de software y las matemáticas aplicadas:
* **Programación de bajo nivel y gestión de recursos:** Manejo de memoria, punteros, compilación y enlazado de librerías externas en C++.
* **Gráficos por computadora (OpenGL):** Uso del pipeline programable (VAO, VBO y shaders GLSL) para dibujar geometría dinámica y texto en pantalla.
* **Análisis numérico aplicado:** Cómo traducir funciones continuas a segmentos discretos en pantalla sin sacrificar ni la precisión visual ni los fotogramas por segundo (FPS).

---

## El Reto Principal: Optimización y Muestreo Adaptativo

Uno de los aspectos más interesantes e instructivos al construir un graficador desde cero es resolver el dilema entre **precisión visual** y **rendimiento**.

### ¿Por qué no usar un paso fijo?
La forma más sencilla de graficar una función $f(x)$ en un intervalo $[a, b]$ es dividir el dominio en $N$ puntos equidistantes con un paso constante $\Delta x = \frac{b - a}{N}$ y unirlos con segmentos de recta. Sin embargo, este enfoque ingenuo presenta dos problemas graves:
1. **Desperdicio de recursos en zonas suaves:** Si una función es casi lineal (como $f(x) = 2x + 1$ o las regiones planas de una curva), calcular miles de puntos produce exactamente la misma línea recta, saturando la CPU y enviando vértices innecesarios a la GPU.
2. **Pérdida de detalle en zonas críticas:** Si la función oscila rápidamente (como $f(x) = \sin(1/x)$) o tiene cambios bruscos de pendiente y asíntotas (como $f(x) = \tan(x)$), un paso fijo demasiado grande "salta" sobre los picos y valles, generando gráficas poligonales, inexactas o con artefactos visuales.

### ¿Cómo decide Graphonaut cuándo graficar de manera fina y cuándo no?
Para resolver esto, el motor de graficado implementa un **sistema de optimización y muestreo adaptativo**. En lugar de tratar todo el dominio por igual, el programa evalúa dinámicamente el comportamiento local de la función y el nivel de zoom de la cámara:

* **Detección de curvatura y cambio de pendiente:** Al evaluar puntos consecutivos, el sistema analiza cuánto varía la inclinación de la curva. Si el cambio en la pendiente entre un segmento y el siguiente supera un umbral de tolerancia, la región se considera de *alta complejidad* y se subdivide con un paso $\Delta x$ mucho más fino.
* **Resolución gruesa en zonas planas:** Cuando la función mantiene una tendencia aproximadamente recta (variación angular mínima), el algoritmo permite pasos más largos, ahorrando evaluaciones de la expresión matemática y reduciendo drásticamente el número de vértices enviados a OpenGL.
* **Adaptación al nivel de zoom y campo de visión:** La densidad de muestreo se ajusta en función del rango visible en la cámara. Al hacer *zoom in*, el sistema recalcula los detalles finos solo dentro de la ventana visible, evitando procesar regiones que están fuera de la pantalla (*frustum/viewport culling* básico).

Gracias a este enfoque, se logra un equilibrio inteligente: **máxima suavidad donde el ojo humano nota la curvatura, y máxima velocidad donde la geometría es simple**.

---

## Arquitectura y Características Técnicas

* **Evaluación dinámica de expresiones:** Integración con **ExprTk** (`exprtk.hpp`), que permite parsear y compilar cadenas de texto matemáticas introducidas por el usuario para evaluarlas repetidamente con alto rendimiento.
* **Pipeline gráfico con OpenGL moderno:**
  * Shaders GLSL dedicados para el trazado de curvas y ejes (`shader.vs`, `shader.fs`).
  * Shaders para elementos de interfaz y cajas delimitadoras (`box.vs`, `box.fs`).
  * Shaders específicos para renderizado de texto (`text.vs`, `text.fs`).
* **Sistema de cámara interactiva:** Encapsulado en `camera.h`, permite desplazarse por el plano y ajustar el nivel de acercamiento de forma fluida.
* **Renderizado tipográfico:** Combinación de **FreeType** para fuentes TrueType (`.ttf`) de alta calidad y `stb_easy_font.h` para texto ligero de depuración o interfaz rápida.

---

## Estructura del Proyecto

```text
Graphonaut/
├── assets/
│   └── fonts/          # Fuentes TrueType (.ttf) utilizadas para la interfaz y etiquetas
├── dlls/               # Librerías dinámicas requeridas en tiempo de ejecución (Windows)
├── include/            # Archivos de cabecera propios (camera.h, shader.h)
├── shaders/            # Shaders GLSL de vértices (.vs) y fragmentos (.fs)
├── src/                # Código fuente principal (Graphonaut.cpp)
├── vendor/             # Dependencias de terceros (GLAD, ExprTk, stb_easy_font)
├── Graphonaut.slnx     # Archivo de solución de Visual Studio
├── Graphonaut.vcxproj  # Archivo de proyecto de Visual Studio
└── README.md           # Documentación del proyecto
```

---

## Tecnologías y Dependencias

| Componente | Tecnología | Rol en el proyecto |
| :--- | :--- | :--- |
| **Lenguaje** | C++ | Lógica principal, estructuras de datos y optimización numérica. |
| **Gráficos** | OpenGL + [GLAD](https://glad.dav1d.de/) | Renderizado acelerado por hardware y carga de funciones modernas de OpenGL. |
| **Ventanas e Input** | FreeGLUT (`freeglut.dll`) | Gestión del contexto gráfico, ventana y eventos de teclado/ratón. |
| **Parser Matemático** | [ExprTk](https://github.com/ArashPartow/exprtk) | Interpretación y evaluación rápida de fórmulas matemáticas. |
| **Tipografía** | [FreeType](https://freetype.org/) + `stb_easy_font` | Renderizado de ejes numéricos, fórmulas y etiquetas en pantalla. |

---

## Requisitos e Instalación

### Requisitos previos
* Sistema operativo **Windows**.
* **Microsoft Visual Studio** con la carga de trabajo *Desarrollo para el escritorio con C++*.
* Controladores de video con soporte para OpenGL.

### Cómo compilar y ejecutar
1. Clona este repositorio:
   ```bash
   git clone https://github.com/carlosquijada211/graphonaut.git
   cd graphonaut
   ```
2. Abre `Graphonaut.slnx` (o `Graphonaut.vcxproj`) con **Visual Studio**.
3. Verifica que las librerías dinámicas `freeglut.dll` y `freetype.dll` (ubicadas en `dlls/`) estén disponibles en el directorio del ejecutable generado (por ejemplo, `x64/Debug/` o `x64/Release/`).
4. Selecciona la configuración deseada (**Debug** o **Release**) y presiona **F5** para compilar y ejecutar.

---

## Aprendizajes Clave

Construir **Graphonaut** a mano dejó lecciones valiosas que siguen siendo fundamentales en el desarrollo de software:
* Entender el costo real de evaluar una función matemática miles de veces por segundo y cómo las decisiones algorítmicas impactan directamente la fluidez visual.
* Aprender a estructurar un proyecto en C++ separando responsabilidades (cámara, shaders, lógica principal y dependencias de terceros).
* Valorar la depuración manual de errores de enlazado, punteros y shaders GLSL como la mejor forma de comprender cómo funciona realmente la computadora por debajo.

## Autor

* **Carlos Quijada** — [@carlosquijada211](https://github.com/carlosquijada211)
