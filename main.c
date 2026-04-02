#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"

// Pinos dos LEDs
#define semC_RED 27
#define semC_YLW 12
#define semC_GRN 14

// Botão único
#define BOTAO    21   // Botão no GPIO 21

// Estados
// 0 = Vermelho
// 1 = Verde
// 2 = Amarelo
// 3 = Amarelo Piscante
int semC_estado_atual = 0;

// Controle do botão
int botao_estado_anterior = 1;  // começa em nível alto (pull-up)
int modo_piscante = 0;          // 0 = ciclo normal, 1 = amarelo piscante

void inicializar_pinos() {
    // LEDs
    gpio_reset_pin(semC_RED);
    gpio_set_direction(semC_RED, GPIO_MODE_OUTPUT);

    gpio_reset_pin(semC_YLW);
    gpio_set_direction(semC_YLW, GPIO_MODE_OUTPUT);

    gpio_reset_pin(semC_GRN);
    gpio_set_direction(semC_GRN, GPIO_MODE_OUTPUT);

    // Botão
    gpio_reset_pin(BOTAO);
    gpio_set_direction(BOTAO, GPIO_MODE_INPUT);
    gpio_pullup_en(BOTAO);     // habilita pull-up
    gpio_pulldown_dis(BOTAO);  // desabilita pull-down
}

// Função para verificar botão com debounce e alternar modo
void verificar_botao() {
    int leitura = gpio_get_level(BOTAO);

    if (leitura == 0 && botao_estado_anterior == 1) {
        // Detectou transição de solto -> pressionado
        vTaskDelay(50 / portTICK_PERIOD_MS); // debounce simples
        if (gpio_get_level(BOTAO) == 0) {
            modo_piscante = !modo_piscante; // alterna entre normal e piscante
            if (modo_piscante) {
                printf("Entrou em modo Amarelo Piscante!\n");
            } else {
                printf("Voltou ao modo Semáforo Normal!\n");
                semC_estado_atual = 0; // volta para vermelho
            }
        }
    }

    botao_estado_anterior = leitura;
}

void app_main() {
    printf("Semáforo\n");
    inicializar_pinos();

    while (true) {
        verificar_botao();

        if (modo_piscante == 1) {
            // Estado piscante independente
            printf("Amarelo Piscante!\n");
            gpio_set_level(semC_RED, 0);
            gpio_set_level(semC_GRN, 0);

            gpio_set_level(semC_YLW, 1);
            vTaskDelay(300 / portTICK_PERIOD_MS);
            gpio_set_level(semC_YLW, 0);
            vTaskDelay(500 / portTICK_PERIOD_MS);

            // Continua piscando até apertar o botão novamente
            continue;
        }

        // Caso contrário, ciclo normal do semáforo
        switch(semC_estado_atual) {
            case 0: // Vermelho
                printf("Pare!\n");
                gpio_set_level(semC_RED, 1);
                gpio_set_level(semC_YLW, 0);
                gpio_set_level(semC_GRN, 0);
                vTaskDelay(3000 / portTICK_PERIOD_MS);
                semC_estado_atual = 1;
                break;

            case 1: // Verde
                printf("Siga!\n");
                gpio_set_level(semC_RED, 0);
                gpio_set_level(semC_YLW, 0);
                gpio_set_level(semC_GRN, 1);
                vTaskDelay(3000 / portTICK_PERIOD_MS);
                semC_estado_atual = 2;
                break;

            case 2: // Amarelo
                printf("Atenção!\n");
                gpio_set_level(semC_RED, 0);
                gpio_set_level(semC_YLW, 1);
                gpio_set_level(semC_GRN, 0);
                vTaskDelay(2000 / portTICK_PERIOD_MS);
                semC_estado_atual = 0;
                break;
        }
    }
}
