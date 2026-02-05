#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h> 
#include <time.h>
#include <math.h> 

#define VAZIO 0
#define SAUDAVEL 1
#define DOENTE -1
#define MORTO -2

// Variáveis globais
int vivos = 0; 
int interacoes = 0;

//O ponteiro de atividade é o responsável por garantir uma condição de parada que garante o mesmo resultado que se rodasse a quantidade máxima de interações, pois se após uma interação não houver nem chance de contaminação ou de morte o estado do programa não será mudado
int calcularPosicao(int* matriz, int i, int j, int TOTAL_COLUNAS, int* atividade_ptr, int* morto) {
    int endereco_fisico = i * TOTAL_COLUNAS + j; //conversão do endereço de matriz para o endereço em vetor
    int estado_atual = matriz[endereco_fisico];

    switch (estado_atual) {
        case VAZIO: return VAZIO; 
        
        case MORTO: 
            // isso satizfaz a condição que um morto pode espalhar por uma interação completa
            if (morto[endereco_fisico] == 0) {
                morto[endereco_fisico] = 1; 
                *atividade_ptr = 1; 
                return MORTO; 
            } else {
                morto[endereco_fisico] = 0; 
                return VAZIO;
            }
            
        case DOENTE: { 
            int caso = rand() % 10000;
            
            *atividade_ptr = 1;
            if (caso <= 999) return SAUDAVEL;      // Cura
            if (caso <= 3999) return DOENTE;    // Continua
            return MORTO;                      // Morre
        }
        case SAUDAVEL: { 
            //Se verrifica se não há nenhum vizinho morto ou doente, pois é uma condição para uma pessoa saudável ficar doente
            if (matriz[endereco_fisico - TOTAL_COLUNAS] < 0 ||
                matriz[endereco_fisico + TOTAL_COLUNAS] < 0 ||
                (j > 0 && matriz[endereco_fisico - 1] < 0) ||
                (j < TOTAL_COLUNAS - 1 && matriz[endereco_fisico + 1] < 0)) 
            {
                *atividade_ptr = 1;
                return DOENTE;
            }
            return SAUDAVEL; 
        }
    }
}

int main(int argc, char *argv[]) {
    int TOTAL_LINHAS, TOTAL_COLUNAS;
    int my_rank, num_process;
    int *matrizAtual, *matrizProx;
    int *morto; 
    int vivos_global_inicial = 0; 

    double start_time, end_time; 

    MPI_Init(&argc, &argv);
    MPI_Comm_size(MPI_COMM_WORLD, &num_process);
    MPI_Comm_rank(MPI_COMM_WORLD, &my_rank);

    int minhas_linhas;
    int linhas_base = 0;
    int linhas_resto = 0;

    
    if (my_rank == 0) {
        
        FILE *arquivo = fopen("realdata.dat", "r");
        if (!arquivo) {
            printf("Erro: Nao foi possivel abrir baseDeDados.txt\n");
            MPI_Abort(MPI_COMM_WORLD, 1);
        }
        fscanf(arquivo, "%d %d", &TOTAL_LINHAS, &TOTAL_COLUNAS);
        
        int* matriz_global_temp = (int*)calloc(TOTAL_LINHAS * TOTAL_COLUNAS, sizeof(int));
        
        for (int i = 0; i < TOTAL_LINHAS * TOTAL_COLUNAS; i++) {
            fscanf(arquivo, "%d", &matriz_global_temp[i]);
            if (matriz_global_temp[i] == 1 || matriz_global_temp[i] == -1) {
                vivos++;
            }
        }
        fclose(arquivo);
        vivos_global_inicial = vivos;
        
        //comunicação global com outros processos passando parâmetros globais
        MPI_Bcast(&TOTAL_LINHAS, 1, MPI_INT, 0, MPI_COMM_WORLD);
        MPI_Bcast(&TOTAL_COLUNAS, 1, MPI_INT, 0, MPI_COMM_WORLD);
        MPI_Bcast(&vivos, 1, MPI_INT, 0, MPI_COMM_WORLD);

        linhas_base = TOTAL_LINHAS / num_process;
        linhas_resto = TOTAL_LINHAS % num_process;
        minhas_linhas = (my_rank == num_process - 1) ? (linhas_base + linhas_resto) : linhas_base;

        // faz esta alocação de +2 pois para o calculo das extremidades são necessários dados dos vizinhos, logo esta parte já está reservada
        matrizAtual = (int*)calloc((minhas_linhas + 2) * TOTAL_COLUNAS, sizeof(int));
        matrizProx = (int*)calloc((minhas_linhas + 2) * TOTAL_COLUNAS, sizeof(int));
        morto = (int*)calloc((minhas_linhas + 2) * TOTAL_COLUNAS, sizeof(int)); 
        
        memcpy(&matrizAtual[TOTAL_COLUNAS], &matriz_global_temp[0], minhas_linhas * TOTAL_COLUNAS * sizeof(int));

        int offset_global_linhas = minhas_linhas; 
        for (int i = 1; i < num_process; i++) {
            int linhas_para_este_rank = (i == num_process - 1) ? (linhas_base + linhas_resto) : linhas_base;
            
            MPI_Send(
                &matriz_global_temp[offset_global_linhas * TOTAL_COLUNAS], 
                linhas_para_este_rank * TOTAL_COLUNAS,                   
                MPI_INT, i, 0, MPI_COMM_WORLD
            );
            offset_global_linhas += linhas_para_este_rank;
        }
        
        free(matriz_global_temp);

    } else { 

        MPI_Bcast(&TOTAL_LINHAS, 1, MPI_INT, 0, MPI_COMM_WORLD);
        MPI_Bcast(&TOTAL_COLUNAS, 1, MPI_INT, 0, MPI_COMM_WORLD);
        MPI_Bcast(&vivos, 1, MPI_INT, 0, MPI_COMM_WORLD);

        // faz o calculo dos endereços no qual cada processo vai trabalhar com o caso especial do último pegando o resto da divisão
        linhas_base = TOTAL_LINHAS / num_process;
        linhas_resto = TOTAL_LINHAS % num_process;
        minhas_linhas = (my_rank == num_process - 1) ? (linhas_base + linhas_resto) : linhas_base;
        
        matrizAtual = (int*)calloc((minhas_linhas + 2) * TOTAL_COLUNAS, sizeof(int));
        matrizProx = (int*)calloc((minhas_linhas + 2) * TOTAL_COLUNAS, sizeof(int));
        morto = (int*)calloc((minhas_linhas + 2) * TOTAL_COLUNAS, sizeof(int));
                
        MPI_Recv(
            &matrizAtual[TOTAL_COLUNAS],       
            minhas_linhas * TOTAL_COLUNAS,     
            MPI_INT, 0, 0,
            MPI_COMM_WORLD, MPI_STATUS_IGNORE
        );
    }
    
    //simulação
    
    int vivos_global = vivos; 
    interacoes = 0; 
    int atividade_global = 1; // condição de parada global, se nenhum processo teve atividades esse valor vai a 0
    
    srand(time(NULL) + my_rank); 

    MPI_Barrier(MPI_COMM_WORLD);
    start_time = MPI_Wtime();


    while (interacoes < TOTAL_LINHAS * TOTAL_COLUNAS && vivos_global > 0 && atividade_global) {
        
        int vizinho_cima = (my_rank == 0) ? MPI_PROC_NULL : my_rank - 1;
        int vizinho_baixo = (my_rank == num_process - 1) ? MPI_PROC_NULL : my_rank + 1;

        MPI_Sendrecv(
            &matrizAtual[TOTAL_COLUNAS], TOTAL_COLUNAS, MPI_INT, vizinho_cima, 0,
            &matrizAtual[(minhas_linhas + 1) * TOTAL_COLUNAS], TOTAL_COLUNAS, MPI_INT, vizinho_baixo, 0,
            MPI_COMM_WORLD, MPI_STATUS_IGNORE
        );
        MPI_Sendrecv(
            &matrizAtual[minhas_linhas * TOTAL_COLUNAS], TOTAL_COLUNAS, MPI_INT, vizinho_baixo, 1,
            &matrizAtual[0], TOTAL_COLUNAS, MPI_INT, vizinho_cima, 1,
            MPI_COMM_WORLD, MPI_STATUS_IGNORE
        );

        int vivos_local = 0;
        int atividade_local = 0;

        for (int i = 1; i <= minhas_linhas; i++) {
            for (int j = 0; j < TOTAL_COLUNAS; j++) {
                int idx = i * TOTAL_COLUNAS + j;
                
                matrizProx[idx] = calcularPosicao(matrizAtual, i, j, TOTAL_COLUNAS, &atividade_local, morto);
                
                if (matrizProx[idx] == 1 || matrizProx[idx] == -1) {
                    vivos_local++;
                }
            }
        }

        //parâmetros de comunicação para calculo individual de condição de parada
        MPI_Allreduce(&vivos_local, &vivos_global, 1, MPI_INT, MPI_SUM, MPI_COMM_WORLD);
        MPI_Allreduce(&atividade_local, &atividade_global, 1, MPI_INT, MPI_LOR, MPI_COMM_WORLD);

        // realiza a troca das matrizes k-1 e k
        int* temp = matrizAtual;
        matrizAtual = matrizProx;
        matrizProx = temp;
        
        interacoes++;
    }

    // espera todos os processos terminarem de calcular a condição de parada e encerrarem juntos para o cálculo do tempo
    MPI_Barrier(MPI_COMM_WORLD);
    end_time = MPI_Wtime();

    //coleta de dados
    if (my_rank == 0) {
       
        // processo mestre aloca espaço suficiente para receber os dados dos processos escravos e copia a sua parte dos dados processados
        int* matriz_final = (int*)calloc(TOTAL_LINHAS * TOTAL_COLUNAS, sizeof(int));
        memcpy(matriz_final, &matrizAtual[TOTAL_COLUNAS], minhas_linhas * TOTAL_COLUNAS * sizeof(int));
        
        //faz o recebimento dos dados dos escravos com o ultimo escravo podendo conter mais dados se o tamanho da matriz a ser análisada não for um multiplo da quantidade de processos alocados
        int offset_global_linhas = minhas_linhas;
        for (int i = 1; i < num_process; i++) {
            int linhas_do_rank = (i == num_process - 1) ? (linhas_base + linhas_resto) : linhas_base;
            
            MPI_Recv(
                &matriz_final[offset_global_linhas * TOTAL_COLUNAS], 
                linhas_do_rank * TOTAL_COLUNAS,
                MPI_INT, i, 0,
                MPI_COMM_WORLD, MPI_STATUS_IGNORE
            );
            //faz a realocação do ponteiro de dados para o próximo elemento
            offset_global_linhas += linhas_do_rank;
        }
        
        printf("Simulacao concluida em %d iteracoes.\n", interacoes);
        printf("Vivos Iniciais: %d, Vivos Finais: %d\n", vivos_global_inicial, vivos_global);
        printf("Tempo de execucao (MPI): %f segundos\n", end_time - start_time); 
        
        FILE *resultado = fopen("resultados_mpi.txt", "w");
        if (resultado == NULL) {
            printf("Erro ao salvar o arquivo de resultados!\n");
        } else {
            fprintf(resultado, "%d %d\n", vivos_global_inicial - vivos_global, vivos_global);
            for (int i = 0; i < TOTAL_LINHAS; i++) {
                for (int j = 0; j < TOTAL_COLUNAS; j++) {
                    fprintf(resultado, "%d ", matriz_final[i * TOTAL_COLUNAS + j]);
                }
                fprintf(resultado, "\n");
            }
            fclose(resultado);
        }
        free(matriz_final);
        
    } else {
        MPI_Send(&matrizAtual[TOTAL_COLUNAS], minhas_linhas * TOTAL_COLUNAS, MPI_INT, 0, 0, MPI_COMM_WORLD);
    }

    free(matrizAtual);
    free(matrizProx);
    free(morto); 

    MPI_Finalize();
    return 0;
}