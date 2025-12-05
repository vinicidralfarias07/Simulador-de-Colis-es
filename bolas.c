// Vinicius C Farias
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include "raylib.h"
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Estrutura representando uma bola
typedef struct {
    Vector2 pos;      // posição (x, y)
    Vector2 vel;      // velocidade (vx, vy)
    float raio;       // raio da bola
    float massa;      // massa proporcional à área
    Color cor;        // cor da bola
} Bola;

// Gera número aleatório no intervalo [a, b)
static float aleatorio(float a, float b) {
    return a + (b - a) * ((float)rand() / (float)RAND_MAX);
}

// Gera cor aleatória
static Color corAleatoria() {
    return (Color){
        150 + rand()%106,
        150 + rand()%106,
        150 + rand()%106,
        255
    };
}

// Distância ao quadrado
static float distancia2(Vector2 a, Vector2 b) {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return dx*dx + dy*dy;
}

// Coloca bolas em posições aleatórias sem sobreposição
static void inicializarBolas(
    Bola *bolas, int n, int largura, int altura,
    float raioMin, float raioMax, float velocidadeMedia
) {
    for (int i = 0; i < n; i++) {
        int tentativas = 0;

        while (1) {
            tentativas++;

            float r = aleatorio(raioMin, raioMax);
            Vector2 pos = { aleatorio(r, largura-r), aleatorio(r, altura-r) };

            // Verifica se está colidindo com outras bolas na inicialização
            int ok = 1;
            for (int j = 0; j < i; j++) {
                float distMin = r + bolas[j].raio + 1.0f;
                if (distancia2(pos, bolas[j].pos) < distMin * distMin) {
                    ok = 0;
                    break;
                }
            }

            if (ok) {
                float ang = aleatorio(0, 2*M_PI);
                float vel = aleatorio(0.5f*velocidadeMedia, 1.5f*velocidadeMedia);

                bolas[i].pos = pos;
                bolas[i].vel = (Vector2){ cosf(ang)*vel, sinf(ang)*vel };
                bolas[i].raio = r;
                bolas[i].massa = M_PI * r * r;
                bolas[i].cor = corAleatoria();
                break;
            }

            if (tentativas > 2000) {
                // fallback caso falhe muitas vezes
                bolas[i].pos = (Vector2){ largura/2, altura/2 };
                bolas[i].vel = (Vector2){ aleatorio(-velocidadeMedia, velocidadeMedia),
                                          aleatorio(-velocidadeMedia, velocidadeMedia) };
                bolas[i].raio = r;
                bolas[i].massa = M_PI * r * r;
                bolas[i].cor = corAleatoria();
                break;
            }
        }
    }
}

// Trata colisões com paredes
static void colisaoParede(Bola *b, int largura, int altura) {
    if (b->pos.x - b->raio < 0) {
        b->pos.x = b->raio;
        b->vel.x *= -1;
    }
    if (b->pos.x + b->raio > largura) {
        b->pos.x = largura - b->raio;
        b->vel.x *= -1;
    }
    if (b->pos.y - b->raio < 0) {
        b->pos.y = b->raio;
        b->vel.y *= -1;
    }
    if (b->pos.y + b->raio > altura) {
        b->pos.y = altura - b->raio;
        b->vel.y *= -1;
    }
}

// Colisão elástica entre duas bolas
static void colisaoBolas(Bola *a, Bola *b) {
    Vector2 n = { b->pos.x - a->pos.x, b->pos.y - a->pos.y };
    float dist = sqrtf(n.x*n.x + n.y*n.y);

    if (dist == 0) return;

    Vector2 normal = { n.x/dist, n.y/dist };
    float sobreposicao = (a->raio + b->raio) - dist;

    if (sobreposicao > 0) {
        // Corrige posições para não ficarem sobrepostas
        float massaTotal = a->massa + b->massa;
        float proporA = b->massa / massaTotal;
        float proporB = a->massa / massaTotal;

        a->pos.x -= normal.x * sobreposicao * proporA;
        a->pos.y -= normal.y * sobreposicao * proporA;
        b->pos.x += normal.x * sobreposicao * proporB;
        b->pos.y += normal.y * sobreposicao * proporB;

        // Faz colisão elástica
        Vector2 velRel = { b->vel.x - a->vel.x, b->vel.y - a->vel.y };
        float velNormal = velRel.x*normal.x + velRel.y*normal.y;

        if (velNormal > 0) return;

        float restitui = 1.0f; // 1 = perfeitamente elástica
        float impulso = -(1.0f + restitui) * velNormal;
        impulso /= (1.0f/a->massa + 1.0f/b->massa);

        Vector2 J = { impulso * normal.x, impulso * normal.y };

        a->vel.x -= J.x / a->massa;
        a->vel.y -= J.y / a->massa;
        b->vel.x += J.x / b->massa;
        b->vel.y += J.y / b->massa;
    }
}

int main(int argc, char *argv[]) {

    int largura = 1024, altura = 768;
    int nBolas = 30;
    float velocidadeMedia = 200.0f;
    float dtFixo = 0.0f;

    // Argumentos de linha de comando
    if (argc >= 2) nBolas = atoi(argv[1]);
    if (argc >= 4) { largura = atoi(argv[2]); altura = atoi(argv[3]); }
    if (argc >= 5) velocidadeMedia = atof(argv[4]);
    if (argc >= 6) dtFixo = atof(argv[5]);

    InitWindow(largura, altura, "Simulacao de Colisoes - Bolas");
    SetTargetFPS(60);

    srand(time(NULL));

    Bola *bolas = malloc(sizeof(Bola) * nBolas);

    inicializarBolas(bolas, nBolas, largura, altura, 6.0f, 22.0f, velocidadeMedia);

    while (!WindowShouldClose()) {

        float dt = (dtFixo > 0) ? dtFixo : GetFrameTime();

        // Atualiza posições
        for (int i = 0; i < nBolas; i++) {
            bolas[i].pos.x += bolas[i].vel.x * dt;
            bolas[i].pos.y += bolas[i].vel.y * dt;

            colisaoParede(&bolas[i], largura, altura);
        }

        // Colisão entre bolas
        for (int i = 0; i < nBolas; i++) {
            for (int j = i + 1; j < nBolas; j++) {
                float somaR = bolas[i].raio + bolas[j].raio;
                if (distancia2(bolas[i].pos, bolas[j].pos) < somaR*somaR)
                    colisaoBolas(&bolas[i], &bolas[j]);
            }
        }

        // Desenho
        BeginDrawing();
        ClearBackground(RAYWHITE);

        for (int i = 0; i < nBolas; i++) {
            DrawCircleV(bolas[i].pos, bolas[i].raio, bolas[i].cor);
        }

        DrawText(TextFormat("Bolas: %d  FPS: %d", nBolas, GetFPS()), 10, 10, 20, DARKGRAY);

        EndDrawing();
    }

    free(bolas);
    CloseWindow();
    return 0;
}

