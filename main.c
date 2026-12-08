/*
    Prof. Janniele Aparecida Soares Araújo
    Arcabouço para desenvolvimento do trabalho da disciplina de AEDSII 2020-1, utilizando os exemplos dos livros
    de Schildt, H. C Completo e Total. Ed. McGraw-Hill e de Ferraz, I. N. Programação com Arquivos. Editora Manole Ltda
      sobre o problema de funcionários e algoritmos.
*/
#include <stdio.h>
#include <stdlib.h>

#include "ordenacao_busca.h"
#include "lista.h"
#include "particoes.h"
#include "intercalacao.h"
#include "arvore_binaria.h"
#include "arvore_b_mais.h"
#include <string.h>
int menu(){
    int op;

    printf("\n\n**************MENU************** \n\nBASE DE DADOS\n");

    printf("\nDigite 1 para utilizar a base de dados funcionario de teste.");
    printf("\nDigite 2 se desejar imprimir a base de dados funcionario.");
    printf("\nDigite 3 se desejar imprimir o indice primario da base de funcionarios.");


    printf("\n\nINTERCALACAO\n");
    printf("\nDigite 4 para utilizar a estrutura de intercalacao teste.");
    printf("\nDigite 5, 6  para gerar particoes ordenadas utilizando, respectivamente, os metodos: classificacao interna ou selecao natural.");
    printf("\nDigite 7 para criar uma pilha com o conteudo das particoes geradas.");
    printf("\nDigite 8 ou 9 para intercalar as particoes: metodo basico ou arvore de vencedores, respectivamente.");

    printf("\n\nINSERTION SORT E ARVORE BINARIA, ARVORE B\n");
    printf("\nDigite 10 para criar arvores binarias em memoria interna e externa.");
    printf("\nDigite 11 para ordenar a base de dados utilizando o metodo insertion sort em disco. ");
    printf("\nDigite 12 para criar Arvore B+ de prefixo simples. ");
    printf("\nDigite 13 para buscar um funcionario na Arvore B+. ");
    printf("\nDigite 14 para remover um funcionario da Arvore B+. ");
	printf("\nDigite 15 para imprimir a Arvore B+. ");

    printf("\nDigite -1 para sair: ");
    scanf("%d", &op);

    return op;

}

int main(){

    /*criando um arquivo lógico para abir para leitura e escrita o arquivo binário*/
    FILE* arq = fopen("base_funcionarios.dat", "wb+");
    if(arq == NULL) {
        printf("Arquivo base_funcionarios.dat nao encontrado.\n");
        return 1;
    }

    /*criando um arquivo lógico para abir para leitura e escrita do arquivo de indice primario ordenado*/
    FILE* arqIndicePrimario = fopen("IndicePrimarioFunc.dat", "wb+");
    if(arqIndicePrimario == NULL) {
        printf("Arquivo IndicePrimarioFunc.dat nao encontrado.\n");
        return 1;
    }

    /*criando um arquivo lógico para abir para leitura e escrita do arquivo de indice primario não ordenado*/
    FILE* arqIndicePrimarioNaoOrdenado = fopen("IndicePrimarioFuncNaoOrdenado.dat", "wb+");
    if(arqIndicePrimarioNaoOrdenado == NULL) {
        printf("Arquivo IndicePrimarioFuncNaoOrdenado.dat nao encontrado.\n");
        return 1;
    }

    /*criando um arquivo lógico para abir para leitura e escrita da árvore binária externa*/
    FILE* arqArvoreBinariaExterna = fopen("ArvoreBinariaExternaFunc.dat", "wb+");
    if(arqArvoreBinariaExterna == NULL) {
        printf("Arquivo ArvoreBinariaExternaFunc.dat nao encontrado.\n");
        return 1;
    }


    int op = menu();
    int nFunc = 0;

    int nParticoes = 0, nElementos = 0;
    Lista  * nomes = NULL;

    TPilha **vetPilhas = NULL;
    int crioubase = 0, crioulistadenomes = 0, criouparticoes = 0, crioupilhas = 0, criouarvorebmais = 0;
    //ponteiro para salvar o início da lista de nomes
    Lista *prox = NULL;
    int *vetTopo = NULL;

    while(op!=-1){
        switch (op){
            case (1):
                //criando a base de dados de funcionários teste e o arquivo de índice primário
                nFunc = 20;
                cria_base_dados_funcionarios_teste(arq, arqIndicePrimario, arqIndicePrimarioNaoOrdenado, nFunc);
                crioubase = 1;
                break;
            case (2):
                //imprime a base de dados dos funcionários
                if(crioubase==1)
                    imprime_base_dados_funcionarios(arq, nFunc);
                else  printf("Base de dados inexistente para ser impressa, crie utilizando a opcao 1 do menu!!!\n");
                break;
            case (3):
                //imprime o arquivo de índices primários
                if(crioubase==1){
                    printf("\nArquivo ordenado\n ch:rrn\n");
                    imprime_indice_primario_funcionarios(arqIndicePrimario,nFunc);
                    printf("\nArquivo nao ordenado\n ch:rrn\n");
                    imprime_indice_primario_funcionarios(arqIndicePrimarioNaoOrdenado,nFunc);
                }else  printf("Indice primario inexistente para ser impresso, sera criado apos a definicao da base de dados utilizando a opcao 1 do menu!!!\n");
                break;
            case (4):
                nParticoes = 10;
                nElementos = 2;
                printf("\n\nEstrutura preparada: 10 nomes de arquivos e memoria para 2 funcionarios. Na selecao natural, cada particao pode conter mais de 2 registros.\n");
                nomes = cria("p1.dat", cria("p2.dat", cria("p3.dat", cria("p4.dat", cria("p5.dat",  cria("p6.dat",  cria("p7.dat",  cria("p8.dat",  cria("p9.dat",  cria("p10.dat", NULL))))))))));
                crioulistadenomes = 1;
                imprime(nomes);
                break;
            case (5):
                if(crioulistadenomes){
                    //cria as particões que contém a base de dados de funcionários usando o método classificação interna
                    printf("\n\nGerando particoes, utilizando o metodo de classificacao interna.\n");
                    classificacao_interna(arq, nomes, nElementos, nFunc);
                    //salvando o ponteiro para o início da lista de nomes
                    prox = nomes;
                    criouparticoes=1;
                }else printf("Lista de nomes de arquivos inexistente para gerar particoes, crie a estrutura de intercalacao utilizando a opcao 4 do menu!!!\n");
                break;
            case (6):
                if (!crioubase) {
                    printf("Crie primeiro a base usando a opcao 1.\n");
                } else if (!crioulistadenomes) {
                    printf("Crie primeiro a estrutura usando a opcao 4.\n");
                } else {
                    int geradas = selecao_natural(arq, nomes, nElementos, nFunc, 1);
                    if (geradas > 0) {
                        nParticoes = geradas;
                        prox = nomes;
                        criouparticoes = 1;
                        crioupilhas = 0;
                    } else criouparticoes = 0;
                }
                break;
           case (7):
                if(criouparticoes){
                    //criando pilha com o conteúdo das partições geradas
                    vetPilhas = (TPilha **) malloc(sizeof(TPilha *) * (nParticoes));
                    vetTopo = (int *) malloc(sizeof(int) * (nParticoes));
                    for(int p = 0 ; p < nParticoes ; p++){
                        //alocando a memória para salvar uma pilha para cada particao
                        /* Cada particao pode ter tamanho diferente. */
                    FILE *medida = fopen(nomes->nome, "rb");
                    if (!medida) { printf("Erro ao abrir particao.\n"); break; }
                    fseek(medida, 0, SEEK_END);
                    long bytes = ftell(medida);
                    fclose(medida);
                    int qtd = (int)((bytes + tamanho_registro() - 1) / tamanho_registro());
                    vetPilhas[p] = (TPilha *) malloc(sizeof(TPilha) * qtd);
                        //abrindo primeira partição para leitura
                        FILE *part = fopen(nomes->nome, "rb+");
                        printf("Particao %s \n", nomes->nome);
                        nomes = nomes->prox;
                        //imprimindo os funcionários gravados nas partições
                        imprime_base_dados_funcionarios(part, qtd);
                        //inicializando os topos das pilhas
                        vetTopo[p] = -1;
                        //criando pilha através da leitura da partição
                        cria_pilha_particao(vetPilhas[p], part, qtd, &vetTopo[p],p);
                        //fechando a partição
                        fclose(part);
                    }
                    crioupilhas = 1;
                    nomes = prox;
                }else printf("Particoes nao foram criadas, crie as particoes utilizando as opcoes 5 ou 6  do menu!!!\n");
                break;
            case (8):
                if(criouparticoes){
                    printf("\n\nIntercalando as particoes, utilizando o metodo de intercalacao basico.\n");
                    intercalacao_basico("arquivo_intercalado.dat", nParticoes, nomes);
                    //imprimindo o arquivo intercalado
                    FILE *fi = fopen("arquivo_intercalado.dat","rb+");
                    imprime_base_dados_funcionarios(fi,nFunc);
                    fclose(fi);
                }else printf("Particoes nao foram criadas, crie as particoes utilizando as opcoes 5 ou 6 do menu!!!\n");
                break;
              case (9):   // o resultado dessa intercalação deve ser comparado ao resultado do case 8
                if(criouparticoes){
                    printf("\n\nIntercalando as particoes, utilizando a arvore de vencedores.\n");
                    intercalacao_arvore_de_vencedores("arquivo_intercalado.dat", nParticoes, nomes);
                    //imprimindo o arquivo intercalado
                    FILE *fi = fopen("arquivo_intercalado.dat","rb+");
                    imprime_base_dados_funcionarios(fi,nFunc);
                    fclose(fi);
                }else printf("Particoes nao foram criadas, crie as particoes utilizando as opcoes 5 ou 6 do menu!!!\n");
                break;
            case (10):
                //cria árvore binária em memória utilizando o arquivo de índice primário ordenado
                if(crioubase==1){
                    printf("\nArvore binaria em memoria pelo arquivo de  indice primario ordenado\n <nopai <noesq><nodireita> >\n");
                    cria_arvore_binaria_indice_primario(arqIndicePrimario,nFunc);
                    printf("\nArvore binaria em memoria pelo arquivo de indice primario nao ordenado\n <nopai <noesq><nodireita> >\n");
                    cria_arvore_binaria_indice_primario(arqIndicePrimarioNaoOrdenado,nFunc);
                    printf("\nArvore binaria externa pelo arquivo de base de dados do funcionario\n <nopai <noesq><nodireita> >\n");

                    arqArvoreBinariaExterna = freopen(
                        "ArvoreBinariaExternaFunc.dat",
                            "wb+",
                        arqArvoreBinariaExterna
                    );

                    if (arqArvoreBinariaExterna == NULL) {
                        printf("Erro ao recriar o arquivo da arvore externa.\n");
                        break;
                    }

                    criar_arvore_binaria_externa(arq,arqArvoreBinariaExterna);
                }else  printf("Arquivo de indice primario inexistente para a criacao da arvore binaria, crie utilizando a opcao 1 do menu!!!\n");
                break;
            case (11):
                 //ordenando a base de dados utilizando ordenação direta no arquivo com o método inseriton sort
                if(crioubase==1){
                    insertion_sort_disco(arq, nFunc);
                    imprime_base_dados_funcionarios(arq, nFunc);
                    //procurando por um funcionário na base de dados usando o método de busca binária
                    int busca_codigo;
                    printf("\n\nInforme o codigo do funcionario procurado (digite -1 caso nao queira procurar um funcionario): ");
                    scanf("%d", &busca_codigo);
                    if(busca_codigo!= -1){
                        TFunc* func = busca_binaria(busca_codigo, arq, nFunc);

                        if (func != NULL) {
                            imprime_funcionario(func);
                            free(func);
                        } else {
                            printf("Funcionario com codigo %d nao encontrado.\n",busca_codigo);
                        }

                    }
                }else printf("Base de dados inexistente para ser ordenada, crie utilizando a opcao 1 do menu!!!\n");
                break;
            case (12):
                if(crioubase==1){
                criar_arvore_b_mais(arq, nFunc);
                criouarvorebmais = 1;
                }else printf("Base de dados inexistente, crie utilizando a opcao 1 do menu!!!\n");
                break;
            case (13):
                if (criouarvorebmais == 1) {
                    int opcaoBusca;
                    int cod;
                    char nome[200];
                    TFunc *f = NULL;

                    printf("\nComo deseja buscar o funcionario?\n");
                    printf("1 - Buscar pelo codigo\n");
                    printf("2 - Buscar pelo nome\n");
                    printf("Escolha uma opcao: ");
                    scanf("%d", &opcaoBusca);

                    if (opcaoBusca == 1) {
                        FILE *m, *i, *d;

                        printf("Informe o codigo: ");
                        scanf("%d", &cod);

                        abrir_arquivos_b_mais(&m, &i, &d);

                        if (m == NULL || i == NULL || d == NULL) {
                            printf("Erro ao abrir os arquivos da arvore B+.\n");
                            fechar_arquivos_b_mais(m, i, d);
                            break;
                        }

                        f = buscar_b_mais(cod, NULL, m, i, d);

                        fechar_arquivos_b_mais(m, i, d);

                    } else if (opcaoBusca == 2) {
                        int erroLeitura = 0;

                        printf("Informe o nome exatamente como gravado: ");
                        scanf(" %199[^\n]", nome);

                        rewind(arq);

                        for (int j = 0; j < nFunc; j++) {
                            if (fseek(arq, (long) j * tamanho_registro(), SEEK_SET) != 0) {
                                printf("Erro ao acessar a base de funcionarios.\n");
                                erroLeitura = 1;
                                break;
                            }

                            TFunc *atual = le_funcionario(arq);

                            if (atual == NULL) {
                                printf("Erro ao ler funcionario da base.\n");
                                erroLeitura = 1;
                                break;
                            }

                            if (strcmp(atual->nome, nome) == 0) {
                                f = atual;
                                break;
                            }

                            free(atual);
                        }

                        if (erroLeitura) {
                            break;
                        }

                    } else {
                        printf("Opcao de busca invalida.\n");
                        break;
                    }

                    if (f != NULL) {
                        imprime_funcionario(f);
                        free(f);
                    } else {
                        printf("Funcionario nao encontrado.\n");
                    }

                } else {
                    printf("Crie a arvore com a opcao 12!\n");
                }

                break;

                case (14):
                // Verifica se a Arvore B+ foi criada
                if (criouarvorebmais == 1) {

                    // Chama a funcao de remocaoã
                    remover_b_mais();

                } else {
                    printf("Arvore B+ inexistente, crie utilizando a opcao 12 do menu!!!\n");
                }
                break;

				case (15):
                if (criouarvorebmais == 1) {
                    imprimir_arvore_b_mais();
                } else {
                    printf("Arvore B+ inexistente, crie utilizando a opcao 12 do menu!!!\n");
                }
                break;
        }

        op = menu();
    }

	while(nomes!=NULL) {
		prox = nomes->prox;
		free(nomes);
		nomes = prox;
	}

	if(vetPilhas!=NULL){
        for(int p = 0; p <nParticoes; p++){
            free(vetPilhas[p]);
        }
        free(vetPilhas);
    }
    free(vetTopo);

    fclose(arqIndicePrimario);
    fclose(arqIndicePrimarioNaoOrdenado);
    fclose(arqArvoreBinariaExterna);
    fclose(arq);

    return 0;
}
