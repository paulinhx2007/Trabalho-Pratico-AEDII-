
#include <string.h>         // memset, memcpy, memmove, strlen, strcmp
#include "arvore_b_mais.h"  // Importa as estruturas, constantes e declaracoes da Arvore B+

/* ======================================================================
   ESCOLHA DA CHAVE DA ARVORE
   0 (padrao) -> a chave e o CODIGO do funcionario (cod), convertido para
                 texto com 10 digitos ("%010d"), para que a ordem alfabetica
                 seja igual a ordem numerica (ex.: "0000000002" < "0000000010").
   1          -> a chave e o NOME do funcionario.
   Para trocar, basta mudar o valor abaixo (ou compilar com
   -DCHAVE_B_MAIS_USA_NOME=1). Nada mais precisa ser alterado.
   ====================================================================== */
#ifndef CHAVE_B_MAIS_USA_NOME
#define CHAVE_B_MAIS_USA_NOME 0
#endif
#define ARQ_META_B_MAIS   "meta_b_mais.dat"
#define ARQ_INDICE_B_MAIS "indice_b_mais.dat"
#define ARQ_DADOS_B_MAIS  "dados_b_mais.dat"

static int ordem_b_mais = ORDEM_B_MAIS;

// Abre um arquivo para leitura e escrita; se ainda nao existir, cria vazio
static FILE *abrir_ou_criar(const char *nome) {
    FILE *f = fopen(nome, "rb+");       // Existe: abre SEM apagar
    if (f == NULL)
        f = fopen(nome, "wb+");         // Nao existe: cria
    return f;
}

// Apaga os arquivos antigos (usado so ao CRIAR a arvore do zero)
static void apagar_arquivos_b_mais(void) {
    remove(ARQ_META_B_MAIS);
    remove(ARQ_INDICE_B_MAIS);
    remove(ARQ_DADOS_B_MAIS);
}

void abrir_arquivos_b_mais(FILE **arq_meta, FILE **arq_indice, FILE **arq_dados) {
    *arq_meta   = abrir_ou_criar(ARQ_META_B_MAIS);
    *arq_indice = abrir_ou_criar(ARQ_INDICE_B_MAIS);
    *arq_dados  = abrir_ou_criar(ARQ_DADOS_B_MAIS);
}

void fechar_arquivos_b_mais(FILE *arq_meta, FILE *arq_indice, FILE *arq_dados) {
    if (arq_meta != NULL)   fclose(arq_meta);
    if (arq_indice != NULL) fclose(arq_indice);
    if (arq_dados != NULL)  fclose(arq_dados);
}

void inicializar_arvore_b_mais(int ordem) {
    ordem_b_mais = ordem;               // A insercao ja cria os metadados na 1a chamada
}
// Cria a Arvore B+ utilizando os funcionarios existentes na base de dados
void criar_arvore_b_mais(FILE *arq_base, int nFunc) {

    FILE *arq_meta = NULL;    // Ponteiro para o arquivo de metadados
    FILE *arq_indice = NULL;  // Ponteiro para o arquivo dos nos internos
    FILE *arq_dados = NULL;   // Ponteiro para o arquivo dos nos folhas
    int inseridos = 0;       // Contador de funcionarios inseridos
    TFunc *func = NULL;      // Ponteiro para o funcionario lido da base

    // Verifica se o arquivo da base de funcionarios existe
    if (arq_base == NULL) {
        printf("Erro: arquivo da base de dados invalido.\n");
        return;              // Encerra a funcao em caso de erro
    }
    // Verifica se a quantidade de funcionarios e valida
    if (nFunc < 0) {
        printf("Erro: quantidade de funcionarios invalida.\n");
        return;
    }
        // Recomeca a arvore do zero
    apagar_arquivos_b_mais();

    // Abre os tres arquivos utilizados pela Arvore B+
    abrir_arquivos_b_mais(&arq_meta, &arq_indice, &arq_dados);
    // Verifica se todos os arquivos foram abertos corretamente
    if (arq_meta == NULL || arq_indice == NULL || arq_dados == NULL) {
        printf("Erro ao abrir os arquivos da Arvore B+.\n");
        // Fecha os arquivos que foram abertos
        if (arq_meta != NULL)
            fclose(arq_meta);
        if (arq_indice != NULL)
            fclose(arq_indice);
        if (arq_dados != NULL)
            fclose(arq_dados);
        return;
    }

    // Inicializa a estrutura da arvore com ordem d = 3
    inicializar_arvore_b_mais(ORDEM_B_MAIS);
    // Posiciona o cursor no inicio da base de funcionarios
    rewind(arq_base);
    // Percorre os funcionarios existentes na base
    for (int i = 0; i < nFunc; i++) {
        // Posiciona no registro i (a base e gravada com passo = tamanho_registro(), que inclui padding)
        fseek(arq_base, (long) i * tamanho_registro(), SEEK_SET);
        // Le um funcionario da posicao atual do arquivo
        func = le_funcionario(arq_base);
        // Verifica se a leitura foi realizada corretamente
        if (func == NULL) {
            printf("Erro ao ler o funcionario %d.\n", i + 1);
            break;
        }
        // Insere o funcionario na estrutura da Arvore B+
        inserir_b_mais(func, arq_meta, arq_indice, arq_dados);
        // Incrementa a quantidade de insercoes solicitadas
        inseridos++;
        // Libera a memoria alocada pela funcao le_funcionario()
        free(func);
        // Evita manter um ponteiro para memoria ja liberada
        func = NULL;
    }
    // Exibe a quantidade de insercoes solicitadas
    printf("\nArvore B+: %d insercoes solicitadas.\n", inseridos);
    // Fecha os arquivos de metadados, indice e dados
    fechar_arquivos_b_mais(arq_meta, arq_indice, arq_dados);
}

/* ======================================================================
   INSERCAO NA ARVORE B+  (funcoes auxiliares "static": so existem neste .c)
   ====================================================================== */

// Gera, em 'chave', o texto usado para ordenar o funcionario na arvore
static void obter_chave_b_mais(TFunc *func, char *chave) {
    memset(chave, 0, TAM_SEPARADOR);                  // Zera todo o vetor (garante o '\0' final)
#if CHAVE_B_MAIS_USA_NOME
    strncpy(chave, func->nome, TAM_SEPARADOR - 1);    // Chave = nome do funcionario
#else
    snprintf(chave, TAM_SEPARADOR, "%010d", func->cod); // Chave = codigo com zeros a esquerda
#endif
}

// Devolve a posicao (em bytes) do fim do arquivo = onde o proximo no sera gravado
static long fim_do_arquivo(FILE *arq) {
    fseek(arq, 0, SEEK_END);   // Vai para o final do arquivo
    return ftell(arq);         // Devolve a posicao atual (tamanho do arquivo)
}

// Le um no de indice que esta na posicao 'pos' do arquivo de indice (1 = ok, 0 = erro)
static int ler_indice(FILE *arq, long pos, TNoIndice *no) {
    if (fseek(arq, pos, SEEK_SET) != 0) return 0;        // Posiciona o cursor no no
    return fread(no, sizeof(TNoIndice), 1, arq) == 1;    // Le o no inteiro de uma vez
}

// Grava um no de indice na posicao 'pos' do arquivo de indice (1 = ok, 0 = erro)
static int escrever_indice(FILE *arq, long pos, TNoIndice *no) {
    if (fseek(arq, pos, SEEK_SET) != 0) return 0;              // Posiciona o cursor
    if (fwrite(no, sizeof(TNoIndice), 1, arq) != 1) return 0;  // Grava o no inteiro
    fflush(arq);                                               // Forca a gravacao em disco
    return 1;
}

// Le uma folha que esta na posicao 'pos' do arquivo de dados (1 = ok, 0 = erro)
static int ler_dados(FILE *arq, long pos, TNoDados *no) {
    if (fseek(arq, pos, SEEK_SET) != 0) return 0;
    return fread(no, sizeof(TNoDados), 1, arq) == 1;
}

// Grava uma folha na posicao 'pos' do arquivo de dados (1 = ok, 0 = erro)
static int escrever_dados(FILE *arq, long pos, TNoDados *no) {
    if (fseek(arq, pos, SEEK_SET) != 0) return 0;
    if (fwrite(no, sizeof(TNoDados), 1, arq) != 1) return 0;
    fflush(arq);
    return 1;
}

// Grava os metadados no inicio do arquivo de metadados (1 = ok, 0 = erro)
static int escrever_metadados(FILE *arq, TMetadados *meta) {
    if (fseek(arq, 0, SEEK_SET) != 0) return 0;
    if (fwrite(meta, sizeof(TMetadados), 1, arq) != 1) return 0;
    fflush(arq);
    return 1;
}

// Altera o campo "pai" de um filho. Se o filho e folha, ele esta no arquivo de dados;
// senao, esta no arquivo de indice. (1 = ok, 0 = erro)
static int atualizar_pai(FILE *arq_indice, FILE *arq_dados, long filho, int filho_e_folha, long novo_pai) {
    if (filho_e_folha) {                                    // Filho esta no arquivo de dados
        TNoDados folha;
        if (!ler_dados(arq_dados, filho, &folha)) return 0; // Le a folha
        folha.pai = novo_pai;                               // Troca o pai
        return escrever_dados(arq_dados, filho, &folha);    // Grava de volta
    } else {                                                // Filho esta no arquivo de indice
        TNoIndice no;
        if (!ler_indice(arq_indice, filho, &no)) return 0;  // Le o no
        no.pai = novo_pai;                                  // Troca o pai
        return escrever_indice(arq_indice, filho, &no);     // Grava de volta
    }
}

// Calcula o SEPARADOR de prefixo simples: o menor prefixo de 'min_dir' que seja
// MAIOR que 'max_esq'. Assim: max_esq < separador <= min_dir.
// (max_esq = maior chave da folha da esquerda; min_dir = menor chave da folha da direita)
static void separador_prefixo(const char *max_esq, const char *min_dir, char *sep) {
    size_t tam = strlen(min_dir);                 // Tamanho da menor chave da direita
    for (size_t t = 1; t <= tam; t++) {           // Testa prefixos de tamanho 1, 2, 3...
        memset(sep, 0, TAM_SEPARADOR);            // Limpa o separador
        memcpy(sep, min_dir, t);                  // Copia os t primeiros caracteres
        if (strcmp(sep, max_esq) > 0) return;     // Se ja e maior que a esquerda, serve
    }
}

// Mensagem padrao para falhas de leitura/gravacao
static void erro_io_b_mais(void) {
    printf("Erro de leitura/gravacao nos arquivos da Arvore B+. Insercao cancelada.\n");
}

// Insercao de funcionarios
void inserir_b_mais(TFunc *func, FILE *arq_meta, FILE *arq_indice, FILE *arq_dados) {

    TMetadados meta;                 // Metadados da arvore (raiz, altura...)
    TNoDados folha;                  // Folha onde o funcionario sera inserido
    char chave[TAM_SEPARADOR];       // Chave do funcionario que esta sendo inserido
    char chave_reg[TAM_SEPARADOR];   // Chave de um registro que ja esta na folha
    int tem_meta = 0;                // 1 se ja existe um metadado valido no arquivo
    long pos_folha;                  // Posicao (em bytes) da folha escolhida
    int pos;                         // Posicao do novo registro dentro da folha

    // ---------- 1) Validacao dos parametros ----------
    if (func == NULL || arq_meta == NULL || arq_indice == NULL || arq_dados == NULL) {
        printf("Erro: parametros invalidos na insercao da Arvore B+.\n");
        return;
    }

    // Gera a chave textual do funcionario
    obter_chave_b_mais(func, chave);

    // ---------- 2) Le os metadados (ou cria a arvore se ainda estiver vazia) ----------
    if (fseek(arq_meta, 0, SEEK_END) == 0 && ftell(arq_meta) >= (long) sizeof(TMetadados)) {
        rewind(arq_meta);                                           // Volta ao inicio
        tem_meta = (fread(&meta, sizeof(TMetadados), 1, arq_meta) == 1); // Le os metadados
    }

    if (!tem_meta || meta.raiz == PONTEIRO_NULO) {   // Arvore vazia: cria a primeira folha
        memset(&folha, 0, sizeof(TNoDados));         // Zera a folha
        folha.m = 0;                                 // Nenhum registro ainda
        folha.pai = PONTEIRO_NULO;                   // A raiz nao tem pai
        folha.prox = PONTEIRO_NULO;                  // Nao existe proxima folha
        pos_folha = fim_do_arquivo(arq_dados);       // Posicao onde a folha sera gravada
        if (!escrever_dados(arq_dados, pos_folha, &folha)) { erro_io_b_mais(); return; }

        meta.d = ORDEM_B_MAIS;                       // Ordem da arvore
        meta.raiz = pos_folha;                       // A unica folha e a raiz
        meta.raiz_e_folha = 1;                       // Raiz e folha
        meta.altura = 1;                             // Altura 1 = so existe o nivel das folhas
        if (!escrever_metadados(arq_meta, &meta)) { erro_io_b_mais(); return; }
    }

    // ---------- 3) Desce da raiz ate a folha correta ----------
    long atual = meta.raiz;              // Comeca pela raiz
    int atual_e_folha = meta.raiz_e_folha; // 1 se o no 'atual' ja e uma folha
    while (!atual_e_folha) {             // Enquanto 'atual' for no de indice
        TNoIndice no;
        if (!ler_indice(arq_indice, atual, &no)) { erro_io_b_mais(); return; }
        int i = 0;                       // Indice do filho escolhido
        // Avanca enquanto a chave for >= ao separador (chave igual ao separador vai para a direita)
        while (i < no.m && strcmp(chave, no.chaves[i]) >= 0) i++;
        long filho = (i == 0) ? no.p0 : no.ponteiros[i - 1]; // Filho 0 = p0; filho i = ponteiros[i-1]
        atual_e_folha = no.folha;        // Se o campo 'folha' = 1, o filho e uma folha
        atual = filho;                   // Desce para o filho
    }
    pos_folha = atual;                   // Achamos a folha

    // ---------- 4) Le a folha e descobre a posicao de insercao ----------
    if (!ler_dados(arq_dados, pos_folha, &folha)) { erro_io_b_mais(); return; }

    pos = 0;
    while (pos < folha.m) {
        obter_chave_b_mais(&folha.registros[pos], chave_reg);  // Chave do registro existente
        int cmp = strcmp(chave, chave_reg);                    // Compara com a chave nova
        if (cmp == 0) {                                        // Chave repetida: nao insere
            printf("Erro: ja existe funcionario com a chave informada (cod %d). Insercao ignorada.\n", func->cod);
            return;
        }
        if (cmp < 0) break;                                    // Achou o lugar (primeiro maior)
        pos++;
    }

    // ---------- 5) Caso simples: a folha tem espaco ----------
    if (folha.m < MAX_CHAVES_B_MAIS) {
        // Abre espaco deslocando os registros de 'pos' em diante uma casa para a direita
        memmove(&folha.registros[pos + 1], &folha.registros[pos], (folha.m - pos) * sizeof(TFunc));
        folha.registros[pos] = *func;    // Coloca o novo funcionario
        folha.m++;                       // Agora ha mais um registro
        if (!escrever_dados(arq_dados, pos_folha, &folha)) erro_io_b_mais();
        return;                          // Terminou
    }

    // ---------- 6) Folha cheia: DIVISAO (split) da folha ----------
    // Junta os 6 registros antigos + o novo (7 no total) em um vetor temporario ordenado
    TFunc temp[MAX_CHAVES_B_MAIS + 1];
    memcpy(temp, folha.registros, pos * sizeof(TFunc));                     // Os que ficam antes
    temp[pos] = *func;                                                      // O novo
    memcpy(&temp[pos + 1], &folha.registros[pos], (folha.m - pos) * sizeof(TFunc)); // Os que ficam depois

    // A folha antiga fica com os d primeiros (3); a nova folha recebe os outros (4)
    TNoDados nova;
    memset(&nova, 0, sizeof(TNoDados));                                     // Zera a nova folha
    memset(folha.registros, 0, sizeof(folha.registros));                    // Limpa a folha antiga
    memcpy(folha.registros, temp, ORDEM_B_MAIS * sizeof(TFunc));            // Metade esquerda
    folha.m = ORDEM_B_MAIS;                                                 // 3 registros
    nova.m = MAX_CHAVES_B_MAIS + 1 - ORDEM_B_MAIS;                          // 4 registros
    memcpy(nova.registros, &temp[ORDEM_B_MAIS], nova.m * sizeof(TFunc));    // Metade direita
    nova.pai = folha.pai;                                                   // Mesmo pai da folha antiga
    nova.prox = folha.prox;                                                 // Nova folha aponta para a que vinha depois
    long pos_nova = fim_do_arquivo(arq_dados);                              // Nova folha vai para o fim do arquivo
    folha.prox = pos_nova;                                                  // Folha antiga aponta para a nova (lista encadeada)

    if (!escrever_dados(arq_dados, pos_folha, &folha)) { erro_io_b_mais(); return; }
    if (!escrever_dados(arq_dados, pos_nova, &nova)) { erro_io_b_mais(); return; }

    // Separador que sobe para o pai: menor prefixo da 1a chave da direita que seja
    // maior que a ultima chave da esquerda (prefixo simples)
    char sep[TAM_SEPARADOR];                 // Separador a ser inserido no pai
    char max_esq[TAM_SEPARADOR];             // Maior chave da folha da esquerda
    char min_dir[TAM_SEPARADOR];             // Menor chave da folha da direita
    obter_chave_b_mais(&folha.registros[folha.m - 1], max_esq);
    obter_chave_b_mais(&nova.registros[0], min_dir);
    separador_prefixo(max_esq, min_dir, sep);

    // ---------- 7) Sobe o separador pelos nos de indice (repete enquanto houver overflow) ----------
    long esq = pos_folha;        // No da esquerda do ultimo split
    long dir = pos_nova;         // No da direita do ultimo split
    long pai_off = folha.pai;    // Pai dos dois nos (PONTEIRO_NULO se eram a raiz)
    int filhos_folha = 1;        // 1 enquanto esq/dir forem folhas

    while (1) {
        // ----- 7a) Nao ha pai: cria uma NOVA RAIZ (a arvore cresce em altura) -----
        if (pai_off == PONTEIRO_NULO) {
            TNoIndice raiz;
            memset(&raiz, 0, sizeof(TNoIndice));              // Zera a nova raiz
            raiz.m = 1;                                       // Uma unica chave
            raiz.folha = filhos_folha;                        // Indica se os filhos sao folhas
            raiz.pai = PONTEIRO_NULO;                         // Raiz nao tem pai
            raiz.p0 = esq;                                    // Primeiro filho = no da esquerda
            memcpy(raiz.chaves[0], sep, TAM_SEPARADOR);       // Separador
            raiz.ponteiros[0] = dir;                          // Segundo filho = no da direita
            long pos_raiz = fim_do_arquivo(arq_indice);       // Grava no fim do arquivo de indice
            if (!escrever_indice(arq_indice, pos_raiz, &raiz)) { erro_io_b_mais(); return; }
            // Os dois filhos agora tem a nova raiz como pai
            if (!atualizar_pai(arq_indice, arq_dados, esq, filhos_folha, pos_raiz)) { erro_io_b_mais(); return; }
            if (!atualizar_pai(arq_indice, arq_dados, dir, filhos_folha, pos_raiz)) { erro_io_b_mais(); return; }
            meta.raiz = pos_raiz;                             // Atualiza os metadados
            meta.raiz_e_folha = 0;                            // A raiz agora e no de indice
            meta.altura++;                                    // Cresceu um nivel
            if (!escrever_metadados(arq_meta, &meta)) erro_io_b_mais();
            return;                                           // Terminou
        }

        // ----- 7b) Existe pai: le o pai e acha a posicao do filho da esquerda -----
        TNoIndice pai;
        if (!ler_indice(arq_indice, pai_off, &pai)) { erro_io_b_mais(); return; }
        int j;                                                // Indice do filho 'esq' dentro do pai
        if (pai.p0 == esq) j = 0;
        else for (j = 1; j <= pai.m; j++) if (pai.ponteiros[j - 1] == esq) break;

        // ----- 7c) O pai tem espaco: insere o separador e termina -----
        if (pai.m < MAX_CHAVES_B_MAIS) {
            for (int k = pai.m; k > j; k--) {                 // Desloca chaves e ponteiros para a direita
                memcpy(pai.chaves[k], pai.chaves[k - 1], TAM_SEPARADOR);
                pai.ponteiros[k] = pai.ponteiros[k - 1];
            }
            memcpy(pai.chaves[j], sep, TAM_SEPARADOR);        // Novo separador na posicao j
            pai.ponteiros[j] = dir;                           // Novo filho logo a direita do separador
            pai.m++;                                          // Mais uma chave
            if (!escrever_indice(arq_indice, pai_off, &pai)) erro_io_b_mais();
            return;                                           // Terminou
        }

        // ----- 7d) O pai esta cheio: DIVISAO do no de indice -----
        // Vetores temporarios com 7 chaves e 8 filhos (o no cheio + o que esta subindo)
        char tc[MAX_CHAVES_B_MAIS + 1][TAM_SEPARADOR];        // Chaves temporarias
        long tf[MAX_CHAVES_B_MAIS + 2];                       // Filhos temporarios
        tf[0] = pai.p0;                                       // Primeiro filho
        for (int k = 0; k < pai.m; k++) {                     // Copia o conteudo atual do pai
            memcpy(tc[k], pai.chaves[k], TAM_SEPARADOR);
            tf[k + 1] = pai.ponteiros[k];
        }
        for (int k = pai.m; k > j; k--) {                     // Abre espaco na posicao j
            memcpy(tc[k], tc[k - 1], TAM_SEPARADOR);
            tf[k + 1] = tf[k];
        }
        memcpy(tc[j], sep, TAM_SEPARADOR);                    // Insere o separador
        tf[j + 1] = dir;                                      // Insere o novo filho

        // A chave do meio (posicao d) SOBE para o avo; nao fica em nenhum dos dois nos
        TNoIndice irmao;
        memset(&irmao, 0, sizeof(TNoIndice));                 // Zera o novo no
        int d = ORDEM_B_MAIS;                                 // d = 3

        // No da esquerda (o proprio 'pai'): chaves 0..d-1 e filhos 0..d
        memset(pai.chaves, 0, sizeof(pai.chaves));            // Limpa as chaves antigas
        memset(pai.ponteiros, 0, sizeof(pai.ponteiros));      // Limpa os ponteiros antigos
        pai.m = d;
        pai.p0 = tf[0];
        for (int k = 0; k < d; k++) {
            memcpy(pai.chaves[k], tc[k], TAM_SEPARADOR);
            pai.ponteiros[k] = tf[k + 1];
        }

        // No da direita (novo): chaves d+1..2d e filhos d+1..2d+1
        irmao.m = MAX_CHAVES_B_MAIS - d;                      // 3 chaves
        irmao.folha = pai.folha;                              // Mesmo nivel => mesmo tipo de filhos
        irmao.pai = pai.pai;                                  // Mesmo pai (pode mudar se o avo dividir)
        irmao.p0 = tf[d + 1];
        for (int k = 0; k < irmao.m; k++) {
            memcpy(irmao.chaves[k], tc[d + 1 + k], TAM_SEPARADOR);
            irmao.ponteiros[k] = tf[d + 2 + k];
        }

        long pos_irmao = fim_do_arquivo(arq_indice);          // Novo no vai para o fim do arquivo
        if (!escrever_indice(arq_indice, pai_off, &pai)) { erro_io_b_mais(); return; }
        if (!escrever_indice(arq_indice, pos_irmao, &irmao)) { erro_io_b_mais(); return; }

        // Os filhos que foram para o novo no precisam apontar para ele como pai
        for (int k = d + 1; k <= MAX_CHAVES_B_MAIS + 1; k++)
            if (!atualizar_pai(arq_indice, arq_dados, tf[k], pai.folha, pos_irmao)) { erro_io_b_mais(); return; }

        // Prepara a proxima volta: agora quem "dividiu" foi o no de indice
        memcpy(sep, tc[d], TAM_SEPARADOR);                    // Chave do meio sobe
        esq = pai_off;                                        // Esquerda = no antigo
        dir = pos_irmao;                                      // Direita = no novo
        pai_off = pai.pai;                                    // Proximo pai = avo
        filhos_folha = 0;                                     // Agora esq/dir sao nos de indice
    }
}

// Busca de funcionarios
// Retorna uma copia alocada (malloc) do funcionario encontrado, ou NULL se nao existir.
// O chamador deve dar free() no resultado.
// Regras nos nos de indice: chave < separador -> esquerda; chave >= separador -> direita.
// A existencia da chave so e confirmada ao chegar na folha.
TFunc *buscar_b_mais(int cod, const char *nome, FILE *arq_meta, FILE *arq_indice, FILE *arq_dados) {

    TMetadados meta;                 // Metadados da arvore
    TNoIndice  no;                   // No de indice atual
    TNoDados   folha;                // Folha onde a chave deve estar
    TFunc      alvo;                 // Funcionario "modelo" usado so para gerar a chave de busca
    char chave[TAM_SEPARADOR];       // Chave procurada
    char chave_reg[TAM_SEPARADOR];   // Chave de um registro da folha

    if (arq_meta == NULL || arq_indice == NULL || arq_dados == NULL)
        return NULL;

    // Gera a chave de busca pelo mesmo caminho da insercao (mesmo formato garantido)
    memset(&alvo, 0, sizeof(TFunc));
    alvo.cod = cod;
    if (nome != NULL)
        strncpy(alvo.nome, nome, sizeof(alvo.nome) - 1);
    obter_chave_b_mais(&alvo, chave);

    // ---------- 1) Le os metadados para descobrir a raiz ----------
    if (fseek(arq_meta, 0, SEEK_SET) != 0) return NULL;
    if (fread(&meta, sizeof(TMetadados), 1, arq_meta) != 1) return NULL;
    if (meta.raiz == PONTEIRO_NULO) return NULL;        // Arvore vazia

    long atual = meta.raiz;                 // Comeca pela raiz
    int atual_e_folha = meta.raiz_e_folha;  // 1 se 'atual' ja e uma folha

    // ---------- 2) Desce pelos nos de indice ate chegar a uma folha ----------
    while (!atual_e_folha) {
        if (!ler_indice(arq_indice, atual, &no)) return NULL;

        // Conta quantos separadores sao <= chave (igual vai para a direita)
        int i = 0;
        while (i < no.m && strcmp(chave, no.chaves[i]) >= 0) i++;

        // Filho 0 = p0; filho i = ponteiros[i-1]
        atual = (i == 0) ? no.p0 : no.ponteiros[i - 1];
        atual_e_folha = no.folha;           // Se 'folha' = 1, o filho escolhido e uma folha
    }

    // ---------- 3) Chegou a folha: so aqui da para confirmar a existencia ----------
    if (!ler_dados(arq_dados, atual, &folha)) return NULL;

    for (int i = 0; i < folha.m; i++) {
        obter_chave_b_mais(&folha.registros[i], chave_reg);
        int cmp = strcmp(chave, chave_reg);

        if (cmp == 0) {                     // Encontrou
            TFunc *res = (TFunc *) malloc(sizeof(TFunc));
            if (res == NULL) return NULL;
            memcpy(res, &folha.registros[i], sizeof(TFunc));
            return res;
        }
        if (cmp < 0) break;                 // Folha ordenada: a chave nao existe
    }
    return NULL;                            // Nao encontrado
}

// Remocao de funcionarios (parte do colega)
/* ======================================================================
   REMOCAO NA ARVORE B+
   ====================================================================== */

// Retorna o offset do filho de acordo com sua posicao no no de indice
static long obter_filho_remocao(TNoIndice *no, int pos) { //restringe a utilização da função a esse arquivo .c. long: representa o endereço (offset) do filho no arquivo binário. TNoIndice *no: recebe o nó interno. int pos: indica a posição do filho desejado.
    if (pos == 0)
        return no->p0;

    return no->ponteiros[pos - 1];
}
// Localiza a posicao de um filho dentro do no pai
static int localizar_filho_remocao(TNoIndice *pai, long filho) {

    // Percorre todos os filhos do no pai
    for (int i = 0; i <= pai->m; i++) {

        // Verifica se o endereco corresponde ao filho procurado
        if (obter_filho_remocao(pai, i) == filho)
            return i;
    }

    // Retorna -1 caso o filho nao seja encontrado
    return -1;
}
// Localiza a folha correspondente a chave que sera removida
static long localizar_folha_remocao(TMetadados *meta,
                                   FILE *arq_indice,
                                   const char *chave) {

    // Comeca pela raiz da arvore
    long atual = meta->raiz;
    int atual_e_folha = meta->raiz_e_folha;

    // Verifica se a arvore esta vazia
    if (atual == PONTEIRO_NULO)
        return PONTEIRO_NULO;

    // Percorre os nos de indice ate encontrar uma folha
    while (!atual_e_folha) {

        TNoIndice no;

        // Le o no de indice atual
        if (!ler_indice(arq_indice, atual, &no))
            return PONTEIRO_NULO;

        int i = 0;

        // Compara a chave com os separadores
        while (i < no.m && strcmp(chave, no.chaves[i]) >= 0)
            i++;

        // Desce para o filho correspondente
        atual = obter_filho_remocao(&no, i);
        atual_e_folha = no.folha;
    }

    // Retorna o endereco da folha localizada
    return atual;
}
// Localiza a posicao do funcionario dentro da folha
static int localizar_registro_remocao(TNoDados *folha,
                                     const char *chave) {

    char chave_reg[TAM_SEPARADOR];

    // Percorre os registros existentes na folha
    for (int i = 0; i < folha->m; i++) {

        // Obtem a chave do funcionario atual
        obter_chave_b_mais(&folha->registros[i], chave_reg);

        // Verifica se a chave corresponde a procurada
        if (strcmp(chave, chave_reg) == 0)
            return i;
    }

    // Funcionario nao encontrado
    return -1;
}
// Remove um registro da folha e reorganiza o vetor
static void remover_registro_folha(TNoDados *folha, int pos) {

    // Desloca os registros seguintes para a esquerda
    for (int i = pos; i < folha->m - 1; i++) {
        folha->registros[i] = folha->registros[i + 1];
    }

    // Diminui a quantidade de registros da folha
    folha->m--;

    // Limpa a ultima posicao que ficou desocupada
    memset(&folha->registros[folha->m], 0, sizeof(TFunc));
}
// Atualiza o separador entre duas folhas consecutivas
static void atualizar_separador_remocao(TNoIndice *pai,
                                      int pos,
                                      TNoDados *esq,
                                      TNoDados *dir) {

    char max_esq[TAM_SEPARADOR];
    char min_dir[TAM_SEPARADOR];

    // Obtem a maior chave da folha esquerda
    obter_chave_b_mais(&esq->registros[esq->m - 1], max_esq);

    // Obtem a menor chave da folha direita
    obter_chave_b_mais(&dir->registros[0], min_dir);

    // Recalcula o separador utilizando prefixo simples
    separador_prefixo(max_esq, min_dir, pai->chaves[pos]);
}
// Redistribui um registro do irmao esquerdo para a folha atual
static void emprestar_esquerda_folha(TNoDados *folha,
                                    TNoDados *esq,
                                    TNoIndice *pai,
                                    int pos) {

    // Abre espaco no inicio da folha atual
    for (int i = folha->m; i > 0; i--) {
        folha->registros[i] = folha->registros[i - 1];
    }

    // Recebe o ultimo registro do irmao esquerdo
    folha->registros[0] = esq->registros[esq->m - 1];

    // Aumenta a quantidade de registros da folha atual
    folha->m++;

    // Remove o registro emprestado do irmao esquerdo
    remover_registro_folha(esq, esq->m - 1);

    // Atualiza o separador no no pai
    atualizar_separador_remocao(pai, pos - 1, esq, folha);
}
// Redistribui um registro do irmao direito para a folha atual
static void emprestar_direita_folha(TNoDados *folha,
                                   TNoDados *dir,
                                   TNoIndice *pai,
                                   int pos) {

    // Recebe o primeiro registro do irmao direito
    folha->registros[folha->m] = dir->registros[0];

    // Aumenta a quantidade de registros da folha atual
    folha->m++;

    // Remove o registro emprestado do irmao direito
    remover_registro_folha(dir, 0);

    // Atualiza o separador no no pai
    atualizar_separador_remocao(pai, pos, folha, dir);
}
// Concatena duas folhas, mantendo a folha esquerda
static void concatenar_folhas_remocao(TNoDados *esq,
                                      TNoDados *dir) {

    // Copia os registros da folha direita para a esquerda
    for (int i = 0; i < dir->m; i++) {
        esq->registros[esq->m + i] = dir->registros[i];
    }

    // Atualiza a quantidade total de registros
    esq->m += dir->m;

    // Atualiza o encadeamento das folhas
    esq->prox = dir->prox;
}
// Remove um separador e seu ponteiro direito do no de indice
static void remover_separador_indice(TNoIndice *no, int pos) {

    // Desloca as chaves e os ponteiros para a esquerda
    for (int i = pos; i < no->m - 1; i++) {

        memcpy(no->chaves[i],
               no->chaves[i + 1],
               TAM_SEPARADOR);

        no->ponteiros[i] = no->ponteiros[i + 1];
    }

    // Diminui a quantidade de chaves do no
    no->m--;

    // Limpa a ultima chave desocupada
    memset(no->chaves[no->m], 0, TAM_SEPARADOR);

    // Invalida o ultimo ponteiro desocupado
    no->ponteiros[no->m] = PONTEIRO_NULO;
}
// Redistribui uma chave do irmao esquerdo entre nos internos
static void emprestar_esquerda_indice(TNoIndice *no,
                                     TNoIndice *esq,
                                     TNoIndice *pai,
                                     int pos) {

    // Abre espaco para a nova chave e o novo ponteiro
    for (int i = no->m; i > 0; i--) {
        memcpy(no->chaves[i],
               no->chaves[i - 1],
               TAM_SEPARADOR);

        no->ponteiros[i] = no->ponteiros[i - 1];
    }

    // Desce o separador do pai para o no atual
    memcpy(no->chaves[0],
           pai->chaves[pos - 1],
           TAM_SEPARADOR);

    // Reorganiza os ponteiros dos filhos
    no->ponteiros[0] = no->p0;
    no->p0 = esq->ponteiros[esq->m - 1];

    // Sobe a ultima chave do irmao esquerdo para o pai
    memcpy(pai->chaves[pos - 1],
           esq->chaves[esq->m - 1],
           TAM_SEPARADOR);

    // Aumenta a quantidade de chaves do no atual
    no->m++;

    // Remove a chave e o ponteiro transferidos do irmao
    remover_separador_indice(esq, esq->m - 1);
}
// Redistribui uma chave do irmao direito entre nos internos
static void emprestar_direita_indice(TNoIndice *no,
                                    TNoIndice *dir,
                                    TNoIndice *pai,
                                    int pos) {

    // Desce o separador do pai para o final do no atual
    memcpy(no->chaves[no->m],
           pai->chaves[pos],
           TAM_SEPARADOR);

    // Transfere o primeiro filho do irmao direito
    no->ponteiros[no->m] = dir->p0;

    // Sobe a primeira chave do irmao direito para o pai
    memcpy(pai->chaves[pos],
           dir->chaves[0],
           TAM_SEPARADOR);

    // Aumenta a quantidade de chaves do no atual
    no->m++;

    // Atualiza o primeiro filho do irmao direito
    dir->p0 = dir->ponteiros[0];

    // Remove a chave e a referencia redundante
    remover_separador_indice(dir, 0);
}
// Concatena dois nos internos, mantendo o no esquerdo
static void concatenar_indices_remocao(TNoIndice *esq,
                                       TNoIndice *dir,
                                       TNoIndice *pai,
                                       int pos) {

    // Desce o separador do pai para o no esquerdo
    memcpy(esq->chaves[esq->m],
           pai->chaves[pos],
           TAM_SEPARADOR);

    // Incorpora o primeiro filho do no direito
    esq->ponteiros[esq->m] = dir->p0;

    // Contabiliza o separador recebido do pai
    esq->m++;

    // Copia as chaves e os ponteiros do no direito
    for (int i = 0; i < dir->m; i++) {

        memcpy(esq->chaves[esq->m + i],
               dir->chaves[i],
               TAM_SEPARADOR);

        esq->ponteiros[esq->m + i] = dir->ponteiros[i];
    }

    // Atualiza a quantidade total de chaves
    esq->m += dir->m;

    // Remove o separador e o ponteiro direito do pai
    remover_separador_indice(pai, pos);
}

// Atualiza o endereco do pai de todos os filhos de um no
static int atualizar_pais_remocao(FILE *arq_indice,
                                  FILE *arq_dados,
                                  TNoIndice *no,
                                  long no_off) {

    // Percorre todos os filhos do no de indice
    for (int i = 0; i <= no->m; i++) {

        // Obtem o endereco do filho
        long filho = obter_filho_remocao(no, i);

        // Atualiza o endereco do pai do filho
        if (!atualizar_pai(arq_indice,
                           arq_dados,
                           filho,
                           no->folha,
                           no_off)) {
            return 0;
        }
    }

    // Todos os pais foram atualizados com sucesso
    return 1;
}
// Reduz a altura da arvore quando a raiz interna fica vazia
static int reduzir_raiz_remocao(TMetadados *meta,
                                TNoIndice *raiz,
                                FILE *arq_meta,
                                FILE *arq_indice,
                                FILE *arq_dados) {

    // Verifica se a raiz ainda possui chaves
    if (raiz->m != 0)
        return 1;

    // Atualiza o pai da nova raiz
    if (!atualizar_pai(arq_indice,
                       arq_dados,
                       raiz->p0,
                       raiz->folha,
                       PONTEIRO_NULO)) {
        return 0;
    }

    // O unico filho passa a ser a nova raiz
    meta->raiz = raiz->p0;

    // Identifica o tipo da nova raiz
    meta->raiz_e_folha = raiz->folha;

    // Diminui a altura da arvore
    meta->altura--;

    // Grava os metadados atualizados no disco
    return escrever_metadados(arq_meta, meta);
}
// Controla o rebalanceamento dos nos internos
static int rebalancear_indice_remocao(TMetadados *meta,
                                      FILE *arq_meta,
                                      FILE *arq_indice,
                                      FILE *arq_dados,
                                      long no_off) {

    TNoIndice no;

    // Le o no interno que perdeu uma chave
    if (!ler_indice(arq_indice, no_off, &no))
        return 0;

    // Verifica se o no atual e a raiz
    if (no_off == meta->raiz) {

        // Se a raiz ficou vazia, reduz a altura
        if (no.m == 0)
            return reduzir_raiz_remocao(meta,
                                        &no,
                                        arq_meta,
                                        arq_indice,
                                        arq_dados);

        // A raiz pode possuir menos de d chaves
        return 1;
    }

    // Verifica se o no possui a quantidade minima
    if (no.m >= ORDEM_B_MAIS)
        return 1;

     // Declara o pai e os irmaos do no atual
    TNoIndice pai, esq, dir;

    // Obtem o endereco do pai
    long pai_off = no.pai;

    // Verifica se o pai existe
    if (pai_off == PONTEIRO_NULO)
        return 0;

    // Le o no pai no disco
    if (!ler_indice(arq_indice, pai_off, &pai))
        return 0;

    // Localiza a posicao do no atual dentro do pai
    int pos = localizar_filho_remocao(&pai, no_off);

    if (pos == -1)
        return 0;

    // Inicializa os enderecos dos irmaos
    long esq_off = PONTEIRO_NULO;
    long dir_off = PONTEIRO_NULO;

    // Verifica se existe irmao esquerdo
    if (pos > 0)
        esq_off = obter_filho_remocao(&pai, pos - 1);

    // Verifica se existe irmao direito
    if (pos < pai.m)
        dir_off = obter_filho_remocao(&pai, pos + 1);

     // Verifica se existe irmao esquerdo
    if (esq_off != PONTEIRO_NULO) {

        // Le o irmao esquerdo no disco
        if (!ler_indice(arq_indice, esq_off, &esq))
            return 0;

        // Verifica se o irmao pode emprestar uma chave
        if (esq.m > ORDEM_B_MAIS) {

            // Realiza a redistribuicao
            emprestar_esquerda_indice(&no, &esq, &pai, pos);

            // Atualiza o pai do filho transferido
            if (!atualizar_pai(arq_indice,
                               arq_dados,
                               no.p0,
                               no.folha,
                               no_off))
                return 0;

            // Grava o no atual
            if (!escrever_indice(arq_indice, no_off, &no))
                return 0;

            // Grava o irmao esquerdo
            if (!escrever_indice(arq_indice, esq_off, &esq))
                return 0;

            // Grava o pai com o separador atualizado
            if (!escrever_indice(arq_indice, pai_off, &pai))
                return 0;

            // Rebalanceamento concluido
            return 1;
        }
    }

       // Verifica se existe irmao direito
    if (dir_off != PONTEIRO_NULO) {

        // Le o irmao direito no disco
        if (!ler_indice(arq_indice, dir_off, &dir))
            return 0;

        // Verifica se o irmao pode emprestar uma chave
        if (dir.m > ORDEM_B_MAIS) {

            // Realiza a redistribuicao
            emprestar_direita_indice(&no, &dir, &pai, pos);

            // Atualiza o pai do filho transferido
            if (!atualizar_pai(arq_indice,
                               arq_dados,
                               no.ponteiros[no.m - 1],
                               no.folha,
                               no_off))
                return 0;

            // Grava o no atual
            if (!escrever_indice(arq_indice, no_off, &no))
                return 0;

            // Grava o irmao direito
            if (!escrever_indice(arq_indice, dir_off, &dir))
                return 0;

            // Grava o pai com o separador atualizado
            if (!escrever_indice(arq_indice, pai_off, &pai))
                return 0;

            // Rebalanceamento concluido
            return 1;
        }
    }

        // Nenhum dos irmaos pode emprestar uma chave
    // Verifica se existe irmao esquerdo
    if (esq_off != PONTEIRO_NULO) {

        // Concatena o no atual com o irmao esquerdo
        concatenar_indices_remocao(&esq, &no, &pai, pos - 1);

        // Atualiza os pais dos filhos do no resultante
        if (!atualizar_pais_remocao(arq_indice,
                                    arq_dados,
                                    &esq,
                                    esq_off))
            return 0;

        // Grava o no resultante da concatenacao
        if (!escrever_indice(arq_indice, esq_off, &esq))
            return 0;

    } else if (dir_off != PONTEIRO_NULO) {

        // Concatena o no atual com o irmao direito
        concatenar_indices_remocao(&no, &dir, &pai, pos);

        // Atualiza os pais dos filhos do no resultante
        if (!atualizar_pais_remocao(arq_indice,
                                    arq_dados,
                                    &no,
                                    no_off))
            return 0;

        // Grava o no resultante da concatenacao
        if (!escrever_indice(arq_indice, no_off, &no))
            return 0;

    } else {

        // Nao existem irmaos para concatenar
        return 0;
    }

    // Grava o pai apos a remocao do separador
    if (!escrever_indice(arq_indice, pai_off, &pai))
        return 0;

    // Verifica recursivamente o rebalanceamento do pai
    // A função chama a si mesma, mas agora utilizando o endereço do pai.
    return rebalancear_indice_remocao(meta,
                                     arq_meta,
                                     arq_indice,
                                     arq_dados,
                                     pai_off);
}

// Controla o rebalanceamento dos nos folhas
static int rebalancear_folha_remocao(TMetadados *meta,
                                    FILE *arq_meta,
                                    FILE *arq_indice,
                                    FILE *arq_dados,
                                    long folha_off) {

    TNoDados folha;

    // Le a folha que perdeu um registro
    if (!ler_dados(arq_dados, folha_off, &folha))
        return 0;

    // Verifica se a folha e a propria raiz
    if (meta->raiz_e_folha && folha_off == meta->raiz)
        return 1;

    // Verifica se a folha possui a quantidade minima
    if (folha.m >= ORDEM_B_MAIS)
        return 1;

    // Declara o pai e os irmaos da folha atual
    TNoIndice pai;
    TNoDados esq, dir;

    // Obtem o endereco do pai
    long pai_off = folha.pai;

    // Verifica se o pai existe
    if (pai_off == PONTEIRO_NULO)
        return 0;

    // Le o no pai no disco
    if (!ler_indice(arq_indice, pai_off, &pai))
        return 0;

    // Localiza a posicao da folha dentro do pai
    int pos = localizar_filho_remocao(&pai, folha_off);

    if (pos == -1)
        return 0;

    // Inicializa os enderecos dos irmaos
    long esq_off = PONTEIRO_NULO;
    long dir_off = PONTEIRO_NULO;

    // Verifica se existe irmao esquerdo
    if (pos > 0)
        esq_off = obter_filho_remocao(&pai, pos - 1);

    // Verifica se existe irmao direito
    if (pos < pai.m)
        dir_off = obter_filho_remocao(&pai, pos + 1);

        // Verifica se existe irmao esquerdo
    if (esq_off != PONTEIRO_NULO) {

        // Le a folha esquerda no disco
        if (!ler_dados(arq_dados, esq_off, &esq))
            return 0;

        // Verifica se o irmao pode emprestar um registro
        if (esq.m > ORDEM_B_MAIS) {

            // Realiza a redistribuicao
            emprestar_esquerda_folha(&folha, &esq, &pai, pos);

            // Grava a folha atual
            if (!escrever_dados(arq_dados, folha_off, &folha))
                return 0;

            // Grava a folha esquerda
            if (!escrever_dados(arq_dados, esq_off, &esq))
                return 0;

            // Grava o pai com o separador atualizado
            if (!escrever_indice(arq_indice, pai_off, &pai))
                return 0;

            // Rebalanceamento concluido
            return 1;
        }
    }

    // Verifica se existe irmao direito
    if (dir_off != PONTEIRO_NULO) {

        // Le a folha direita no disco
        if (!ler_dados(arq_dados, dir_off, &dir))
            return 0;

        // Verifica se o irmao pode emprestar um registro
        if (dir.m > ORDEM_B_MAIS) {

            // Realiza a redistribuicao
            emprestar_direita_folha(&folha, &dir, &pai, pos);

            // Grava a folha atual
            if (!escrever_dados(arq_dados, folha_off, &folha))
                return 0;

            // Grava a folha direita
            if (!escrever_dados(arq_dados, dir_off, &dir))
                return 0;

            // Grava o pai com o separador atualizado
            if (!escrever_indice(arq_indice, pai_off, &pai))
                return 0;

            // Rebalanceamento concluido
            return 1;
        }
    }

       // Nenhum dos irmaos pode emprestar um registro
    if (esq_off != PONTEIRO_NULO) {

        // Concatena a folha atual com a folha esquerda
        concatenar_folhas_remocao(&esq, &folha);

        // Remove o separador e o ponteiro direito do pai
        remover_separador_indice(&pai, pos - 1);

        // Grava a folha resultante
        if (!escrever_dados(arq_dados, esq_off, &esq))
            return 0;

    } else if (dir_off != PONTEIRO_NULO) {

        // Concatena a folha atual com a folha direita
        concatenar_folhas_remocao(&folha, &dir);

        // Remove o separador e o ponteiro direito do pai
        remover_separador_indice(&pai, pos);

        // Grava a folha resultante
        if (!escrever_dados(arq_dados, folha_off, &folha))
            return 0;

    } else {

        // Nao existem irmaos para concatenar
        return 0;
    }

    // Grava o pai apos a remocao do separador
    if (!escrever_indice(arq_indice, pai_off, &pai))
        return 0;

    // Verifica se o pai necessita de rebalanceamento
    return rebalancear_indice_remocao(meta,
                                     arq_meta,
                                     arq_indice,
                                     arq_dados,
                                     pai_off);
}
// Remove um funcionario da Arvore B+
void remover_b_mais() {

    // Ponteiros para os arquivos da arvore
    FILE *arq_meta = NULL;
    FILE *arq_indice = NULL;
    FILE *arq_dados = NULL;

    // Estruturas utilizadas na remocao
    TMetadados meta;
    TNoDados folha;
    TFunc func;

    // Chave do funcionario procurado
    char chave[TAM_SEPARADOR];

    // Endereco da folha no disco
    long folha_off;

    // Posicao do funcionario dentro da folha
    int pos;

    // Abre os arquivos existentes da Arvore B+
    arq_meta = fopen(ARQ_META_B_MAIS, "rb+");
    arq_indice = fopen(ARQ_INDICE_B_MAIS, "rb+");
    arq_dados = fopen(ARQ_DADOS_B_MAIS, "rb+");

    // Verifica se os arquivos foram abertos corretamente
    if (arq_meta == NULL || arq_indice == NULL || arq_dados == NULL) {

        printf("Erro ao abrir os arquivos da Arvore B+.\n");

        // Fecha os arquivos que foram abertos
        if (arq_meta != NULL)
            fclose(arq_meta);

        if (arq_indice != NULL)
            fclose(arq_indice);

        if (arq_dados != NULL)
            fclose(arq_dados);

        return;
    }
    // Posiciona no inicio do arquivo de metadados
    rewind(arq_meta);

    // Le os metadados da Arvore B+
    if (fread(&meta, sizeof(TMetadados), 1, arq_meta) != 1) {

        printf("Erro ao ler os metadados da Arvore B+.\n");

        // Fecha os arquivos
        fclose(arq_meta);
        fclose(arq_indice);
        fclose(arq_dados);

        return;
    }
        // Verifica se a arvore esta vazia
    if (meta.raiz == PONTEIRO_NULO) {

        printf("A Arvore B+ esta vazia.\n");

        // Fecha os arquivos
        fclose(arq_meta);
        fclose(arq_indice);
        fclose(arq_dados);

        return;
    }
        // Inicializa a estrutura do funcionario
    memset(&func, 0, sizeof(TFunc));

    // Solicita a chave do funcionario
#if CHAVE_B_MAIS_USA_NOME
    printf("Digite o nome do funcionario a remover: ");

    if (scanf(" %199[^\n]", func.nome) != 1) {
#else
    printf("Digite o codigo do funcionario a remover: ");

    if (scanf("%d", &func.cod) != 1) {
#endif
        printf("Chave invalida.\n");

        // Fecha os arquivos
        fclose(arq_meta);
        fclose(arq_indice);
        fclose(arq_dados);

        return;
    }

    // Converte a chave para o formato utilizado na arvore
    obter_chave_b_mais(&func, chave);

        // Localiza a folha que pode conter o funcionario
    folha_off = localizar_folha_remocao(&meta,
                                       arq_indice,
                                       chave);

    // Verifica se a folha foi localizada
    if (folha_off == PONTEIRO_NULO) {

        printf("Nao foi possivel localizar a folha.\n");

        // Fecha os arquivos
        fclose(arq_meta);
        fclose(arq_indice);
        fclose(arq_dados);

        return;
    }

        // Le a folha localizada no arquivo de dados
    if (!ler_dados(arq_dados, folha_off, &folha)) {

        printf("Erro ao ler a folha da Arvore B+.\n");

        // Fecha os arquivos
        fclose(arq_meta);
        fclose(arq_indice);
        fclose(arq_dados);

        return;
    }
       // Localiza o funcionario dentro da folha
    pos = localizar_registro_remocao(&folha, chave);

    // Verifica se o funcionario foi encontrado
    if (pos == -1) {

        printf("Funcionario nao encontrado na Arvore B+.\n");

        // Fecha os arquivos
        fclose(arq_meta);
        fclose(arq_indice);
        fclose(arq_dados);

        return;
    }
       // Desloca os registros posteriores uma posicao para a esquerda
    for (int i = pos; i < folha.m - 1; i++) {
        folha.registros[i] = folha.registros[i + 1];
    }

    // Diminui a quantidade de registros da folha
    folha.m--;

        // Grava a folha modificada no arquivo de dados
    if (!escrever_dados(arq_dados, folha_off, &folha)) {

        printf("Erro ao gravar a folha da Arvore B+.\n");

        // Fecha os arquivos
        fclose(arq_meta);
        fclose(arq_indice);
        fclose(arq_dados);

        return;
    }

        // Verifica a necessidade de rebalanceamento da folha
    if (!rebalancear_folha_remocao(&meta,
                                  arq_meta,
                                  arq_indice,
                                  arq_dados,
                                  folha_off)) {

        printf("Erro no rebalanceamento da Arvore B+.\n");

        // Fecha os arquivos
        fclose(arq_meta);
        fclose(arq_indice);
        fclose(arq_dados);

        return;
    }
       // Fecha os arquivos da Arvore B+
    fclose(arq_meta);
    fclose(arq_indice);
    fclose(arq_dados);

    // Informa que a remocao foi realizada com sucesso
    printf("Funcionario removido com sucesso da Arvore B+.\n");
}

   

   /* =========================================================
   IMPRESSAO DA ARVORE B+
   ========================================================= */

// Funcao auxiliar recursiva para percorrer e imprimir a arvore
static void imprimir_no_b_mais(
    FILE *arq_indice,
    FILE *arq_dados,
    long pos,
    int no_e_folha,
    int nivel
) {
    // Indica o nivel atual com espacos
    for (int i = 0; i < nivel; i++) {
        printf("    ");
    }

    // Caso o no atual seja uma folha
    if (no_e_folha) {
        TNoDados folha;

        // Le a folha no arquivo de dados
        if (!ler_dados(arq_dados, pos, &folha)) {
            printf("Erro ao ler folha na posicao %ld.\n", pos);
            return;
        }

        printf("Folha (posicao %ld) - %d funcionario(s):\n",
               pos, folha.m);

        // Imprime os funcionarios armazenados na folha
        for (int i = 0; i < folha.m; i++) {
            for (int j = 0; j <= nivel; j++) {
                printf("    ");
            }

            printf("Codigo: %d | Nome: %s | CPF: %s | "
                   "Nascimento: %s | Salario: %.2f\n",
                   folha.registros[i].cod,
                   folha.registros[i].nome,
                   folha.registros[i].cpf,
                   folha.registros[i].data_nascimento,
                   folha.registros[i].salario);
        }

        return;
    }

    // Caso o no atual seja um no de indice
    TNoIndice no;

    // Le o no de indice no arquivo correspondente
    if (!ler_indice(arq_indice, pos, &no)) {
        printf("Erro ao ler no de indice na posicao %ld.\n", pos);
        return;
    }

    printf("No de indice (posicao %ld) - %d chave(s): ",
           pos, no.m);

    // Imprime as chaves separadoras do no
    for (int i = 0; i < no.m; i++) {
        printf("[%s] ", no.chaves[i]);
    }

    printf("\n");

    // Percorre todos os filhos do no
    for (int i = 0; i <= no.m; i++) {
        long filho;

        // O primeiro filho fica em p0
        if (i == 0) {
            filho = no.p0;
        } else {
            filho = no.ponteiros[i - 1];
        }

        // Verifica se o ponteiro do filho e valido
        if (filho == PONTEIRO_NULO) {
            continue;
        }

        // Percorre o filho recursivamente
        imprimir_no_b_mais(
            arq_indice,
            arq_dados,
            filho,
            no.folha,
            nivel + 1
        );
    }
}

// Funcao principal de impressao da Arvore B+
void imprimir_arvore_b_mais() {

    FILE *arq_meta = NULL;
    FILE *arq_indice = NULL;
    FILE *arq_dados = NULL;

    TMetadados meta;

    // Abre os arquivos da Arvore B+
    abrir_arquivos_b_mais(
        &arq_meta,
        &arq_indice,
        &arq_dados
    );

    // Verifica se os arquivos foram abertos corretamente
    if (arq_meta == NULL ||
        arq_indice == NULL ||
        arq_dados == NULL) {

        printf("Erro ao abrir os arquivos da Arvore B+.\n");

        fechar_arquivos_b_mais(
            arq_meta,
            arq_indice,
            arq_dados
        );

        return;
    }

    // Le os metadados da arvore
    rewind(arq_meta);

    if (fread(&meta, sizeof(TMetadados), 1, arq_meta) != 1) {
        printf("Arvore B+ vazia ou metadados inexistentes.\n");

        fechar_arquivos_b_mais(
            arq_meta,
            arq_indice,
            arq_dados
        );

        return;
    }

    // Verifica se a arvore esta vazia
    if (meta.raiz == PONTEIRO_NULO) {
        printf("Arvore B+ vazia.\n");

        fechar_arquivos_b_mais(
            arq_meta,
            arq_indice,
            arq_dados
        );

        return;
    }

    printf("\n========== ARVORE B+ ==========\n");
    printf("Altura: %d\n", meta.altura);
    printf("Ordem: %d\n\n", meta.d);

    // Comeca o percurso pela raiz
    imprimir_no_b_mais(
        arq_indice,
        arq_dados,
        meta.raiz,
        meta.raiz_e_folha,
        0
    );

    printf("\n===============================\n");

    // Fecha os arquivos
    fechar_arquivos_b_mais(
        arq_meta,
        arq_indice,
        arq_dados
    );
}
}
