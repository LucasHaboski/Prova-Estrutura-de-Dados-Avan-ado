// Sistema de Gerenciamento de Eventos Criticos - Cidade Inteligente
// Compilar: gcc avl_eventos.c -o avl_eventos

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    ACIDENTE_TRANSITO = 1,
    FALHA_SEMAFORO,
    INTERRUPCAO_ENERGIA,
    ALAGAMENTO,
    INCENDIO
} TipoEvento;

typedef enum {
    ATIVO = 0,
    RESOLVIDO = 1
} StatusEvento;

typedef struct {
    int dia, mes, ano;
    int hora, minuto, segundo;
} DataHora;

typedef struct No {
    int          id;
    TipoEvento   tipo;
    int          severidade; // 1 a 5
    DataHora     timestamp;
    char         regiao[64];
    StatusEvento status;
    int          altura;
    struct No   *esq;
    struct No   *dir;
} No;

static int totalRotacoes = 0;

static int altura(No *n) { return n ? n->altura : 0; }
static int max(int a, int b) { return a > b ? a : b; }
static int fatorBalanceamento(No *n) {
    return n ? altura(n->esq) - altura(n->dir) : 0;
}
static void atualizarAltura(No *n) {
    if (n) n->altura = 1 + max(altura(n->esq), altura(n->dir));
}

static No *rotacaoDireita(No *y) {
    No *x = y->esq, *t2 = x->dir;
    x->dir = y; y->esq = t2;
    atualizarAltura(y); atualizarAltura(x);
    totalRotacoes++;
    return x;
}

static No *rotacaoEsquerda(No *x) {
    No *y = x->dir, *t2 = y->esq;
    y->esq = x; x->dir = t2;
    atualizarAltura(x); atualizarAltura(y);
    totalRotacoes++;
    return y;
}

static No *balancear(No *n) {
    atualizarAltura(n);
    int fb = fatorBalanceamento(n);
    if (fb > 1  && fatorBalanceamento(n->esq) >= 0) return rotacaoDireita(n);          // LL
    if (fb > 1  && fatorBalanceamento(n->esq) <  0) { n->esq = rotacaoEsquerda(n->esq); return rotacaoDireita(n); }  // LR
    if (fb < -1 && fatorBalanceamento(n->dir) <= 0) return rotacaoEsquerda(n);         // RR
    if (fb < -1 && fatorBalanceamento(n->dir) >  0) { n->dir = rotacaoDireita(n->dir); return rotacaoEsquerda(n); } // RL
    return n;
}

static No *criarNo(int id, TipoEvento tipo, int severidade,
                   DataHora ts, const char *regiao, StatusEvento status) {
    No *n = (No *)malloc(sizeof(No));
    if (!n) { fprintf(stderr, "Erro: sem memoria.\n"); exit(EXIT_FAILURE); }
    n->id = id; n->tipo = tipo; n->severidade = severidade;
    n->timestamp = ts;
    strncpy(n->regiao, regiao, sizeof(n->regiao) - 1);
    n->regiao[sizeof(n->regiao) - 1] = '\0';
    n->status = status; n->altura = 1; n->esq = n->dir = NULL;
    return n;
}

No *inserir(No *raiz, int id, TipoEvento tipo, int severidade,
            DataHora ts, const char *regiao, StatusEvento status) {
    if (!raiz) return criarNo(id, tipo, severidade, ts, regiao, status);
    if      (id < raiz->id) raiz->esq = inserir(raiz->esq, id, tipo, severidade, ts, regiao, status);
    else if (id > raiz->id) raiz->dir = inserir(raiz->dir, id, tipo, severidade, ts, regiao, status);
    else { printf("Aviso: evento ID %d ja existe.\n", id); return raiz; }
    return balancear(raiz);
}

No *buscarPorID(No *raiz, int id) {
    if (!raiz || raiz->id == id) return raiz;
    return id < raiz->id ? buscarPorID(raiz->esq, id) : buscarPorID(raiz->dir, id);
}

static No *minimo(No *n) {
    while (n->esq) n = n->esq;
    return n;
}

// verificarStatus=1 aplica a regra de negocio (so RESOLVIDO pode ser removido).
// verificarStatus=0 e usado internamente ao deletar o sucessor no caso de 2 filhos —
// o sucessor pode ser ATIVO, mas essa e uma operacao estrutural, nao uma remocao de negocio.
static No *removerRec(No *raiz, int id, int *removido, int verificarStatus) {
    if (!raiz) {
        if (verificarStatus) printf("Evento ID %d nao encontrado.\n", id);
        *removido = 0;
        return NULL;
    }
    if (id < raiz->id) {
        raiz->esq = removerRec(raiz->esq, id, removido, verificarStatus);
    } else if (id > raiz->id) {
        raiz->dir = removerRec(raiz->dir, id, removido, verificarStatus);
    } else {
        if (verificarStatus && raiz->status != RESOLVIDO) {
            printf("Erro: evento ID %d esta ATIVO. So RESOLVIDOS podem ser removidos.\n", id);
            *removido = 0;
            return raiz;
        }
        *removido = 1;
        if (!raiz->esq || !raiz->dir) {
            No *temp = raiz->esq ? raiz->esq : raiz->dir;
            free(raiz);
            return temp;
        }
        No *suc = minimo(raiz->dir);
        raiz->id = suc->id; raiz->tipo = suc->tipo; raiz->severidade = suc->severidade;
        raiz->timestamp = suc->timestamp;
        strncpy(raiz->regiao, suc->regiao, sizeof(raiz->regiao));
        raiz->status = suc->status;
        int aux = 1;
        raiz->dir = removerRec(raiz->dir, suc->id, &aux, 0);
    }
    return balancear(raiz);
}

No *remover(No *raiz, int id, int *removido) {
    return removerRec(raiz, id, removido, 1);
}

typedef struct { int totalNos, totalAtivos, somaFB; } Metricas;

static void coletarMetricas(No *n, Metricas *m) {
    if (!n) return;
    m->totalNos++;
    if (n->status == ATIVO) m->totalAtivos++;
    int fb = fatorBalanceamento(n);
    m->somaFB += fb < 0 ? -fb : fb;
    coletarMetricas(n->esq, m);
    coletarMetricas(n->dir, m);
}

void liberarArvore(No *n) {
    if (!n) return;
    liberarArvore(n->esq);
    liberarArvore(n->dir);
    free(n);
}

static const char *nomeTipo(TipoEvento t) {
    switch (t) {
        case ACIDENTE_TRANSITO:   return "Acidente de Transito";
        case FALHA_SEMAFORO:      return "Falha em Semaforo";
        case INTERRUPCAO_ENERGIA: return "Interrupcao de Energia";
        case ALAGAMENTO:          return "Alagamento";
        case INCENDIO:            return "Incendio";
        default:                  return "Desconhecido";
    }
}

static const char *nomeStatus(StatusEvento s) {
    return s == ATIVO ? "Ativo" : "Resolvido";
}

static void imprimirNo(No *n) {
    if (!n) return;
    printf("  ID: %-4d | Tipo: %-22s | Sev: %d | Status: %-9s | Regiao: %-10s | %02d/%02d/%04d %02d:%02d | h:%d fb:%d\n",
           n->id, nomeTipo(n->tipo), n->severidade, nomeStatus(n->status), n->regiao,
           n->timestamp.dia, n->timestamp.mes, n->timestamp.ano,
           n->timestamp.hora, n->timestamp.minuto,
           n->altura, fatorBalanceamento(n));
}

static void emOrdem(No *n) {
    if (!n) return;
    emOrdem(n->esq);
    imprimirNo(n);
    emOrdem(n->dir);
}

static void imprimirEstrutura(No *n, int nivel) {
    if (!n) return;
    imprimirEstrutura(n->dir, nivel + 1);
    for (int i = 0; i < nivel; i++) printf("        ");
    printf("[ID:%d h:%d fb:%d]\n", n->id, n->altura, fatorBalanceamento(n));
    imprimirEstrutura(n->esq, nivel + 1);
}

// Consulta por severidade: AVL e ordenada por ID, nao severidade —
// obrigatorio visitar todos os nos. O(n).
void consultaSeveridade(No *raiz, int sevMin, int sevMax, int *contagem) {
    if (!raiz) return;
    consultaSeveridade(raiz->esq, sevMin, sevMax, contagem);
    if (raiz->status == ATIVO && raiz->severidade >= sevMin && raiz->severidade <= sevMax) {
        imprimirNo(raiz); (*contagem)++;
    }
    consultaSeveridade(raiz->dir, sevMin, sevMax, contagem);
}

// Consulta por regiao: em-ordem garante resultado ordenado por ID. O(n).
void consultaRegiao(No *raiz, const char *regiao, int *contagem) {
    if (!raiz) return;
    consultaRegiao(raiz->esq, regiao, contagem);
    if (raiz->status == ATIVO && strcmp(raiz->regiao, regiao) == 0) {
        imprimirNo(raiz); (*contagem)++;
    }
    consultaRegiao(raiz->dir, regiao, contagem);
}

// Consulta por intervalo de ID: aproveita a ordem da AVL para podar ramos
// fora do intervalo. O(log n + k).
void consultaIntervaloID(No *raiz, int idMin, int idMax, int *contagem) {
    if (!raiz) return;
    if (raiz->id > idMin) consultaIntervaloID(raiz->esq, idMin, idMax, contagem);
    if (raiz->id >= idMin && raiz->id <= idMax) { imprimirNo(raiz); (*contagem)++; }
    if (raiz->id < idMax) consultaIntervaloID(raiz->dir, idMin, idMax, contagem);
}

// Status e severidade nao sao a chave da AVL — alterar esses campos
// nao move o no, logo nenhuma rotacao e necessaria.
int alterarStatus(No *raiz, int id) {
    No *no = buscarPorID(raiz, id);
    if (!no)                    { printf("  Erro: ID %d nao encontrado.\n", id); return 0; }
    if (no->status == RESOLVIDO){ printf("  Aviso: ID %d ja esta RESOLVIDO.\n", id); return 0; }
    no->status = RESOLVIDO;
    printf("  Evento ID %d: ATIVO -> RESOLVIDO.\n", id);
    return 1;
}

int atualizarSeveridade(No *raiz, int id, int novaSev) {
    if (novaSev < 1 || novaSev > 5) { printf("  Erro: severidade %d invalida (1-5).\n", novaSev); return 0; }
    No *no = buscarPorID(raiz, id);
    if (!no)                    { printf("  Erro: ID %d nao encontrado.\n", id); return 0; }
    if (no->status == RESOLVIDO){ printf("  Erro: ID %d esta RESOLVIDO.\n", id); return 0; }
    printf("  Evento ID %d: severidade %d -> %d.\n", id, no->severidade, novaSev);
    no->severidade = novaSev;
    return 1;
}

/* ---- Testes ---- */

static DataHora makeTS(int d, int mo, int a, int h, int mi, int s) {
    DataHora ts = {d, mo, a, h, mi, s}; return ts;
}

void testeInsercaoEBalanceamento(void) {
    printf("\n=== TESTE 1: Insercao e Balanceamento ===\n");
    No *raiz = NULL;
    // IDs em ordem crescente causariam lista encadeada sem AVL
    int ids[] = {10, 20, 30, 40, 50, 25};
    TipoEvento tipos[] = { ACIDENTE_TRANSITO, FALHA_SEMAFORO, INTERRUPCAO_ENERGIA, ALAGAMENTO, INCENDIO, ACIDENTE_TRANSITO };
    const char *regioes[] = { "Norte", "Sul", "Leste", "Oeste", "Centro", "Norte" };
    int sevs[] = {3, 2, 5, 1, 4, 3};
    for (int i = 0; i < 6; i++) {
        raiz = inserir(raiz, ids[i], tipos[i], sevs[i], makeTS(1+i,5,2026,8+i,0,0), regioes[i], ATIVO);
        printf("  ID=%d | raiz=%d | h=%d | fb=%d\n", ids[i], raiz->id, altura(raiz), fatorBalanceamento(raiz));
    }
    printf("\nem-ordem:\n"); emOrdem(raiz);
    printf("\nestrutura:\n"); imprimirEstrutura(raiz, 0);
    printf("rotacoes: %d\n", totalRotacoes);
    liberarArvore(raiz);
}

void testeBuscaPorID(void) {
    printf("\n=== TESTE 2: Busca por ID ===\n");
    No *raiz = NULL;
    int ids[] = {15, 10, 20, 5, 12, 17, 25};
    for (int i = 0; i < 7; i++)
        raiz = inserir(raiz, ids[i], INCENDIO, i+1, makeTS(2,5,2026,10,i,0), "Centro", ATIVO);
    int buscar[] = {12, 99, 5, 25};
    for (int i = 0; i < 4; i++) {
        No *e = buscarPorID(raiz, buscar[i]);
        if (e) printf("  ID %d: ENCONTRADO (tipo=%s, sev=%d)\n", buscar[i], nomeTipo(e->tipo), e->severidade);
        else   printf("  ID %d: NAO ENCONTRADO\n", buscar[i]);
    }
    liberarArvore(raiz);
}

void testeRemocao(void) {
    printf("\n=== TESTE 3: Remocao ===\n");
    No *raiz = NULL;
    int removido;
    struct { int id; StatusEvento st; } ev[] = {
        {30,ATIVO},{20,RESOLVIDO},{40,ATIVO},{10,RESOLVIDO},{25,ATIVO},{35,RESOLVIDO},{50,RESOLVIDO}
    };
    for (int i = 0; i < 7; i++)
        raiz = inserir(raiz, ev[i].id, ALAGAMENTO, 3, makeTS(3,5,2026,9,i,0), "Sul", ev[i].st);

    printf("inicial:\n"); emOrdem(raiz);

    printf("\nRemover ID=30 (ATIVO - deve falhar):\n");
    raiz = remover(raiz, 30, &removido);
    printf("resultado: %s\n", removido ? "Removido" : "Bloqueado");

    int rem[] = {20, 35, 10};
    for (int i = 0; i < 3; i++) {
        removido = 0;
        printf("\nRemover ID=%d (RESOLVIDO):\n", rem[i]);
        raiz = remover(raiz, rem[i], &removido);
        if (removido) { printf("OK | h=%d fb=%d\n", altura(raiz), fatorBalanceamento(raiz)); emOrdem(raiz); }
    }
    printf("\nRemover ID=999 (inexistente):\n");
    raiz = remover(raiz, 999, &removido);
    printf("\nestrutura final:\n"); imprimirEstrutura(raiz, 0);
    printf("rotacoes totais: %d\n", totalRotacoes);
    liberarArvore(raiz);
}

void testeRotacoesExplicitas(void) {
    printf("\n=== TESTE 4: Rotacoes ===\n");
    int antes; No *raiz;

    printf("[LL] 30,20,10 -> rotacao direita\n");
    antes = totalRotacoes; raiz = NULL;
    raiz = inserir(raiz, 30, ACIDENTE_TRANSITO, 1, makeTS(1,1,2026,0,0,0), "X", ATIVO);
    raiz = inserir(raiz, 20, ACIDENTE_TRANSITO, 1, makeTS(1,1,2026,0,0,0), "X", ATIVO);
    raiz = inserir(raiz, 10, ACIDENTE_TRANSITO, 1, makeTS(1,1,2026,0,0,0), "X", ATIVO);
    printf("raiz=%d (esp:20) | rot=%d\n", raiz->id, totalRotacoes-antes); liberarArvore(raiz);

    printf("[RR] 10,20,30 -> rotacao esquerda\n");
    antes = totalRotacoes; raiz = NULL;
    raiz = inserir(raiz, 10, ACIDENTE_TRANSITO, 1, makeTS(1,1,2026,0,0,0), "X", ATIVO);
    raiz = inserir(raiz, 20, ACIDENTE_TRANSITO, 1, makeTS(1,1,2026,0,0,0), "X", ATIVO);
    raiz = inserir(raiz, 30, ACIDENTE_TRANSITO, 1, makeTS(1,1,2026,0,0,0), "X", ATIVO);
    printf("raiz=%d (esp:20) | rot=%d\n", raiz->id, totalRotacoes-antes); liberarArvore(raiz);

    printf("[LR] 30,10,20 -> dupla esq-dir\n");
    antes = totalRotacoes; raiz = NULL;
    raiz = inserir(raiz, 30, ACIDENTE_TRANSITO, 1, makeTS(1,1,2026,0,0,0), "X", ATIVO);
    raiz = inserir(raiz, 10, ACIDENTE_TRANSITO, 1, makeTS(1,1,2026,0,0,0), "X", ATIVO);
    raiz = inserir(raiz, 20, ACIDENTE_TRANSITO, 1, makeTS(1,1,2026,0,0,0), "X", ATIVO);
    printf("raiz=%d (esp:20) | rot=%d\n", raiz->id, totalRotacoes-antes); liberarArvore(raiz);

    printf("[RL] 10,30,20 -> dupla dir-esq\n");
    antes = totalRotacoes; raiz = NULL;
    raiz = inserir(raiz, 10, ACIDENTE_TRANSITO, 1, makeTS(1,1,2026,0,0,0), "X", ATIVO);
    raiz = inserir(raiz, 30, ACIDENTE_TRANSITO, 1, makeTS(1,1,2026,0,0,0), "X", ATIVO);
    raiz = inserir(raiz, 20, ACIDENTE_TRANSITO, 1, makeTS(1,1,2026,0,0,0), "X", ATIVO);
    printf("raiz=%d (esp:20) | rot=%d\n", raiz->id, totalRotacoes-antes); liberarArvore(raiz);
}

void testeMetricas(void) {
    printf("\n=== TESTE 5: Metricas ===\n");
    No *raiz = NULL;
    struct { int id, sev; StatusEvento st; const char *reg; } d[] = {
        {50,3,ATIVO,"Norte"},{30,5,RESOLVIDO,"Sul"},{70,2,ATIVO,"Leste"},
        {20,4,ATIVO,"Oeste"},{40,1,RESOLVIDO,"Centro"},{60,3,ATIVO,"Norte"},
        {80,5,ATIVO,"Sul"},{10,2,RESOLVIDO,"Leste"},{45,4,ATIVO,"Oeste"},
    };
    for (int i = 0; i < 9; i++)
        raiz = inserir(raiz, d[i].id, FALHA_SEMAFORO, d[i].sev, makeTS(4,5,2026,10,i,0), d[i].reg, d[i].st);

    Metricas m = {0, 0, 0};
    coletarMetricas(raiz, &m);
    printf("  nos=%d | ativos=%d | resolvidos=%d | altura=%d | fb_raiz=%d | fb_medio=%.2f | rotacoes=%d\n",
           m.totalNos, m.totalAtivos, m.totalNos - m.totalAtivos,
           altura(raiz), fatorBalanceamento(raiz),
           m.totalNos > 0 ? (double)m.somaFB / m.totalNos : 0.0, totalRotacoes);
    printf("\nem-ordem:\n"); emOrdem(raiz);
    printf("\nestrutura:\n"); imprimirEstrutura(raiz, 0);
    liberarArvore(raiz);
}

static No *construirArvoreEtapa2(void) {
    struct { int id; TipoEvento tipo; int sev; const char *reg; StatusEvento st; } d[] = {
        { 10,ACIDENTE_TRANSITO,  2,"Norte",ATIVO     },
        { 20,FALHA_SEMAFORO,     4,"Sul",  ATIVO     },
        { 30,INTERRUPCAO_ENERGIA,5,"Norte",RESOLVIDO },
        { 40,ALAGAMENTO,         1,"Leste",ATIVO     },
        { 50,INCENDIO,           3,"Sul",  ATIVO     },
        { 60,ACIDENTE_TRANSITO,  5,"Norte",ATIVO     },
        { 70,FALHA_SEMAFORO,     2,"Oeste",RESOLVIDO },
        { 80,INTERRUPCAO_ENERGIA,4,"Leste",ATIVO     },
        { 90,ALAGAMENTO,         3,"Sul",  ATIVO     },
        {100,INCENDIO,           1,"Norte",RESOLVIDO },
        {110,ACIDENTE_TRANSITO,  5,"Leste",ATIVO     },
        {120,FALHA_SEMAFORO,     2,"Sul",  ATIVO     },
    };
    No *raiz = NULL;
    int n = (int)(sizeof(d)/sizeof(d[0]));
    for (int i = 0; i < n; i++)
        raiz = inserir(raiz, d[i].id, d[i].tipo, d[i].sev, makeTS(5,5,2026,8,i,0), d[i].reg, d[i].st);
    return raiz;
}

void testeConsultaSeveridade(No *raiz) {
    printf("\n=== TESTE 6: Consulta por severidade ===\n");
    int cnt;
    printf("\n[6a] Sev 3-5 (ATIVOS):\n");   cnt=0; consultaSeveridade(raiz,3,5,&cnt); printf("total: %d\n",cnt);
    printf("\n[6b] Sev 1-2 (ATIVOS):\n");   cnt=0; consultaSeveridade(raiz,1,2,&cnt); printf("total: %d\n",cnt);
    printf("\n[6c] Sev = 5 (ATIVOS):\n");   cnt=0; consultaSeveridade(raiz,5,5,&cnt); printf("total: %d\n",cnt);
    printf("\n[6d] Sev 6-9 (deve ser 0):\n");cnt=0; consultaSeveridade(raiz,6,9,&cnt); printf("total: %d\n",cnt);
}

void testeConsultaRegiao(No *raiz) {
    printf("\n=== TESTE 7: Consulta por regiao ===\n");
    int cnt;
    printf("\n[7a] Norte:\n"); cnt=0; consultaRegiao(raiz,"Norte",&cnt); printf("total: %d\n",cnt);
    printf("\n[7b] Sul:\n");   cnt=0; consultaRegiao(raiz,"Sul",  &cnt); printf("total: %d\n",cnt);
    printf("\n[7c] Leste:\n"); cnt=0; consultaRegiao(raiz,"Leste",&cnt); printf("total: %d\n",cnt);
    printf("\n[7d] Centro (deve ser 0):\n"); cnt=0; consultaRegiao(raiz,"Centro",&cnt); printf("total: %d\n",cnt);
}

void testeConsultaIntervaloID(No *raiz) {
    printf("\n=== TESTE 8: Consulta por intervalo de ID ===\n");
    int cnt;
    printf("\n[8a] IDs 40-90:\n");    cnt=0; consultaIntervaloID(raiz,40, 90,&cnt); printf("total: %d\n",cnt);
    printf("\n[8b] IDs 1-30:\n");     cnt=0; consultaIntervaloID(raiz, 1, 30,&cnt); printf("total: %d\n",cnt);
    printf("\n[8c] IDs 200-300:\n");  cnt=0; consultaIntervaloID(raiz,200,300,&cnt); printf("total: %d\n",cnt);
    printf("\n[8d] ID exato 120:\n"); cnt=0; consultaIntervaloID(raiz,120,120,&cnt); printf("total: %d\n",cnt);
}

void testeEtapa2(void) {
    No *raiz = construirArvoreEtapa2();
    printf("\nem-ordem (12 nos):\n"); emOrdem(raiz);
    printf("\nestrutura:\n"); imprimirEstrutura(raiz, 0);
    testeConsultaSeveridade(raiz);
    testeConsultaRegiao(raiz);
    testeConsultaIntervaloID(raiz);
    liberarArvore(raiz);
}

void testeAtualizacoes(void) {
    printf("\n=== TESTE 9: Atualizacoes ===\n");
    No *raiz = NULL;
    struct { int id, sev; StatusEvento st; } d[] = {
        {10,3,ATIVO},{20,5,ATIVO},{30,2,RESOLVIDO},{40,4,ATIVO},{50,1,ATIVO}
    };
    for (int i = 0; i < 5; i++)
        raiz = inserir(raiz, d[i].id, INCENDIO, d[i].sev, makeTS(6,5,2026,10,i,0), "Teste", d[i].st);

    printf("inicial:\n"); emOrdem(raiz);

    printf("\n[9a] ATIVO->RESOLVIDO ID=20:\n");
    int ok = alterarStatus(raiz, 20);
    No *n = buscarPorID(raiz, 20);
    printf("status=%s | ret=%d (esp: Resolvido/1)\n", nomeStatus(n->status), ok);

    printf("\n[9b] ja-RESOLVIDO ID=30 (deve falhar):\n");
    ok = alterarStatus(raiz, 30);
    printf("ret=%d (esp: 0)\n", ok);

    printf("\n[9c] inexistente ID=99 (deve falhar):\n");
    ok = alterarStatus(raiz, 99);
    printf("ret=%d (esp: 0)\n", ok);

    printf("\n[9d] severidade ID=10 3->5:\n");
    ok = atualizarSeveridade(raiz, 10, 5);
    n = buscarPorID(raiz, 10);
    printf("sev=%d | ret=%d (esp: 5/1)\n", n->severidade, ok);

    printf("\n[9e] RESOLVIDO ID=30 (deve falhar):\n");
    ok = atualizarSeveridade(raiz, 30, 4);
    printf("ret=%d (esp: 0)\n", ok);

    printf("\n[9f] sev invalida 0 e 6 (ambas devem falhar):\n");
    atualizarSeveridade(raiz, 40, 0);
    atualizarSeveridade(raiz, 40, 6);
    n = buscarPorID(raiz, 40);
    printf("sev ID=40=%d (esp: 4, sem alteracao)\n", n->severidade);

    printf("\n[9g] consistencia pos-atualizacoes:\n");
    emOrdem(raiz);
    printf("h=%d | fb=%d | rotacoes=%d\n", altura(raiz), fatorBalanceamento(raiz), totalRotacoes);
    liberarArvore(raiz);
}

/* ---- Menu Interativo ---- */

static int lerInteiro(const char *prompt, int min, int max) {
    char buf[64]; int val;
    while (1) {
        printf("%s", prompt); fflush(stdout);
        if (!fgets(buf, sizeof(buf), stdin)) continue;
        if (sscanf(buf, "%d", &val) == 1 && val >= min && val <= max) return val;
        printf("  Invalido. Digite entre %d e %d.\n", min, max);
    }
}

static void lerString(const char *prompt, char *dest, int maxLen) {
    char buf[128];
    while (1) {
        printf("%s", prompt); fflush(stdout);
        if (!fgets(buf, sizeof(buf), stdin)) continue;
        int len = (int)strlen(buf);
        if (len > 0 && buf[len-1] == '\n') buf[--len] = '\0';
        if (len > 0) { strncpy(dest, buf, maxLen-1); dest[maxLen-1] = '\0'; return; }
        printf("  Campo obrigatorio.\n");
    }
}

static DataHora lerDataHora(void) {
    DataHora ts;
    ts.dia    = lerInteiro("  Dia   (1-31): ", 1, 31);
    ts.mes    = lerInteiro("  Mes   (1-12): ", 1, 12);
    ts.ano    = lerInteiro("  Ano (2000-2099): ", 2000, 2099);
    ts.hora   = lerInteiro("  Hora  (0-23): ", 0, 23);
    ts.minuto = lerInteiro("  Minuto (0-59): ", 0, 59);
    ts.segundo = 0;
    return ts;
}

static void menuCadastro(No **raiz) {
    int op;
    do {
        printf("\n--- CADASTRO ---\n");
        printf("1.Inserir  2.Remover  3.Alterar status  4.Atualizar sev  0.Voltar\n");
        op = lerInteiro("opcao: ", 0, 4);

        if (op == 1) {
            int id = lerInteiro("ID (1-99999): ", 1, 99999);
            if (buscarPorID(*raiz, id)) { printf("ID %d ja existe.\n", id); continue; }
            printf("Tipos: 1=Acidente 2=Semaforo 3=Energia 4=Alagamento 5=Incendio\n");
            int tipo = lerInteiro("Tipo (1-5): ", 1, 5);
            int sev  = lerInteiro("Severidade (1-5): ", 1, 5);
            char reg[64]; lerString("Regiao: ", reg, sizeof(reg));
            DataHora ts = lerDataHora();
            StatusEvento st = lerInteiro("Status 1=Ativo 2=Resolvido: ", 1, 2) == 1 ? ATIVO : RESOLVIDO;
            *raiz = inserir(*raiz, id, (TipoEvento)tipo, sev, ts, reg, st);
            printf("ID %d inserido. h=%d\n", id, altura(*raiz));

        } else if (op == 2) {
            int id = lerInteiro("ID: ", 1, 99999), rem = 0;
            *raiz = remover(*raiz, id, &rem);
            if (rem) printf("ID %d removido.\n", id);

        } else if (op == 3) {
            alterarStatus(*raiz, lerInteiro("ID: ", 1, 99999));

        } else if (op == 4) {
            int id = lerInteiro("ID: ", 1, 99999);
            atualizarSeveridade(*raiz, id, lerInteiro("Nova sev (1-5): ", 1, 5));
        }
    } while (op != 0);
}

static void menuConsultas(No *raiz) {
    int op;
    do {
        printf("\n--- CONSULTAS ---\n");
        printf("1.Por ID  2.Severidade  3.Intervalo ID  0.Voltar\n");
        op = lerInteiro("opcao: ", 0, 3);

        if (op == 1) {
            int id = lerInteiro("ID: ", 1, 99999);
            No *no = buscarPorID(raiz, id);
            if (no) imprimirNo(no); else printf("ID %d nao encontrado.\n", id);

        } else if (op == 2) {
            int sMin = lerInteiro("Sev min (1-5): ", 1, 5);
            int sMax = lerInteiro("Sev max (1-5): ", sMin, 5);
            int cnt = 0;
            consultaSeveridade(raiz, sMin, sMax, &cnt);
            printf("total: %d\n", cnt);

        } else if (op == 3) {
            int idMin = lerInteiro("ID min: ", 1, 99999);
            int idMax = lerInteiro("ID max: ", idMin, 99999);
            int cnt = 0;
            consultaIntervaloID(raiz, idMin, idMax, &cnt);
            printf("total: %d\n", cnt);
        }
    } while (op != 0);
}

static void menuRelatorios(No *raiz) {
    int op;
    do {
        printf("\n--- RELATORIOS ---\n");
        printf("1.Todos  2.Por regiao  3.Metricas  4.Estrutura  0.Voltar\n");
        op = lerInteiro("opcao: ", 0, 4);

        if (op == 1) {
            if (!raiz) { printf("Arvore vazia.\n"); continue; }
            emOrdem(raiz);

        } else if (op == 2) {
            char reg[64]; lerString("Regiao: ", reg, sizeof(reg));
            int cnt = 0; consultaRegiao(raiz, reg, &cnt);
            printf("total: %d\n", cnt);

        } else if (op == 3) {
            Metricas m = {0,0,0}; coletarMetricas(raiz, &m);
            printf("nos=%d | ativos=%d | resolvidos=%d | h=%d | fb_raiz=%d | fb_medio=%.2f | rotacoes=%d\n",
                   m.totalNos, m.totalAtivos, m.totalNos-m.totalAtivos,
                   altura(raiz), fatorBalanceamento(raiz),
                   m.totalNos > 0 ? (double)m.somaFB/m.totalNos : 0.0, totalRotacoes);

        } else if (op == 4) {
            if (!raiz) { printf("Arvore vazia.\n"); continue; }
            imprimirEstrutura(raiz, 0);
        }
    } while (op != 0);
}

static void menuPrincipal(void) {
    No *raiz = construirArvoreEtapa2(); // inicia com 12 eventos de exemplo
    printf("12 eventos carregados.\n");
    int op;
    do {
        printf("\n=== CIDADE INTELIGENTE ===\n");
        printf("1.Cadastro  2.Consultas  3.Relatorios  0.Sair\n");
        op = lerInteiro("opcao: ", 0, 3);
        if      (op == 1) menuCadastro(&raiz);
        else if (op == 2) menuConsultas(raiz);
        else if (op == 3) menuRelatorios(raiz);
    } while (op != 0);
    liberarArvore(raiz);
    printf("Encerrado.\n");
}

int main(void) {
    printf("Sistema de Eventos Criticos - Cidade Inteligente\n\n");

    printf("### ETAPA 1 ###\n");
    testeInsercaoEBalanceamento();
    testeBuscaPorID();
    testeRemocao();
    testeRotacoesExplicitas();
    testeMetricas();

    printf("\n### ETAPA 2 ###\n");
    testeEtapa2();

    printf("\n### ETAPA 3 ###\n");
    testeAtualizacoes();

    printf("\n--- testes concluidos, iniciando menu ---\n");
    menuPrincipal();
    return 0;
}
