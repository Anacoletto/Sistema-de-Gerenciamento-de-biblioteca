#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h> // Para isdigit e tolower

// --- CONSTANTES ---
#define MAX_LIVROS 500
#define MAX_USUARIOS 300
#define MAX_EMPRESTIMOS 1000

#define ARQ_LIVROS "livros.txt"
#define ARQ_USUARIOS "usuarios.txt"
#define ARQ_EMPRESTIMOS "emprestimos.txt"

// --- ESTRUTURAS DE DADOS (PARTE 1) ---

typedef struct {
    int codigo; // Requisito 1: Código do livro (inteiro)
    char titulo[101]; // Requisito 1: Título (string até 100 caracteres)
    char autor[81]; // Requisito 1: Autor (string até 80 caracteres)
    char editora[61]; // Requisito 1: Editora (string até 60 caracteres)
    int ano_publicacao; // Requisito 1: Ano de publicação (inteiro)
    int num_exemplares; // Requisito 1: Número de exemplares disponíveis (Total em estoque)
    int exemplares_disponiveis; // Quantidade atual para empréstimo
    int emprestado_total; // Contador para relatórios
} Livro;

typedef struct {
    int matricula; // Requisito 2: Matrícula (inteiro)
    char nome[101]; // Requisito 2: Nome completo (string até 100 caracteres)
    char curso[51]; // Requisito 2: Curso (string até 50 caracteres)
    char telefone[16]; // Requisito 2: Telefone (string até 15 caracteres)
    int dia, mes, ano; // Requisito 2: Data de cadastro (dia, mês, ano)
} Usuario;

typedef struct {
    int codigo_emprestimo; // Requisito 3: Código do empréstimo (inteiro)
    int matricula_usuario; // Requisito 3: Matrícula do usuário
    int codigo_livro; // Requisito 3: Código do livro
    int dia_emp, mes_emp, ano_emp; // Requisito 3: Data do empréstimo
    int dia_prev_dev, mes_prev_dev, ano_prev_dev; // Requisito 3: Data prevista de devolução
    char status[15]; // Requisito 3: Status ("ATIVO", "DEVOLVIDO", "ATRASADO")
} Emprestimo;

// Vetores para armazenar os dados (PARTE 1)
Livro acervo[MAX_LIVROS];
Usuario usuarios[MAX_USUARIOS];
Emprestimo emprestimos[MAX_EMPRESTIMOS];

// Contadores de elementos
int num_livros = 0;
int num_usuarios = 0;
int num_emprestimos = 0;

// --- FUNÇÕES AUXILIARES DE DATA E UTILIDADE ---

// Função auxiliar para calcular data prevista de devolução (7 dias depois)
void calcularDataDevolucao(int dia_emp, int mes_emp, int ano_emp, int *dia_dev, int *mes_dev, int *ano_dev) {
    struct tm data_emprestimo = {0};
    data_emprestimo.tm_year = ano_emp - 1900;
    data_emprestimo.tm_mon = mes_emp - 1;
    data_emprestimo.tm_mday = dia_emp;

    time_t tempo_emprestimo = mktime(&data_emprestimo);

    if (tempo_emprestimo == (time_t)-1) {
        printf("Erro ao calcular a data. Usando 7 dias diretos (impreciso).\n");
        *dia_dev = dia_emp + 7; *mes_dev = mes_emp; *ano_dev = ano_emp;
        return;
    }

    tempo_emprestimo += 7 * 24 * 60 * 60;

    struct tm *data_devolucao = localtime(&tempo_emprestimo);

    *dia_dev = data_devolucao->tm_mday;
    *mes_dev = data_devolucao->tm_mon + 1;
    *ano_dev = data_devolucao->tm_year + 1900;
}

// Função auxiliar para obter a data atual
void obterDataAtual(int *dia, int *mes, int *ano) {
    time_t t = time(NULL);
    struct tm *data_atual = localtime(&t);

    *dia = data_atual->tm_mday;
    *mes = data_atual->tm_mon + 1;
    *ano = data_atual->tm_year + 1900;
}

// Função que compara duas datas: data1 < data2 retorna < 0, data1 == data2 retorna 0, data1 > data2 retorna > 0
int compararDatas(int d1, int m1, int a1, int d2, int m2, int a2) {
    if (a1 != a2) return a1 - a2;
    if (m1 != m2) return m1 - m2;
    return d1 - d2;
}

// Função para verificar se um empréstimo está em atraso
int estaEmAtraso(int dia_prev, int mes_prev, int ano_prev) {
    int dia_atual, mes_atual, ano_atual;
    obterDataAtual(&dia_atual, &mes_atual, &ano_atual);
    return compararDatas(dia_atual, mes_atual, ano_atual, dia_prev, mes_prev, ano_prev) > 0;
}

// Função para converter string para minúsculas (para pesquisa não sensível a maiúsculas/minúsculas)
void toLowerStr(char *str) {
    for (int i = 0; str[i]; i++) {
        str[i] = tolower(str[i]);
    }
}

// Função auxiliar para copiar arquivo (corrigido para backup)
void copyFile(const char *src, const char *dest) {
    FILE *fsrc = fopen(src, "rb");
    if (fsrc == NULL) return;
    FILE *fdest = fopen(dest, "wb");
    if (fdest == NULL) {
        fclose(fsrc);
        return;
    }
    char buf[1024];
    size_t len;
    while ((len = fread(buf, 1, sizeof(buf), fsrc)) > 0) {
        fwrite(buf, 1, len, fdest);
    }
    fclose(fsrc);
    fclose(fdest);
}

// Função auxiliar para obter status do livro (adicionado para requisito explícito)
const char* getStatusLivro(int disponiveis) {
    return (disponiveis > 0) ? "Disponivel" : "Emprestado";
}

// --- FUNÇÕES DE MANIPULAÇÃO DE ARQUIVOS (PARTE 4) ---

// Carrega dados de Livros
void carregarLivros() {
    FILE *arq = fopen(ARQ_LIVROS, "r");
    if (arq == NULL) {
        printf("[INFO] Arquivo %s nao encontrado. Iniciando com acervo vazio.\n", ARQ_LIVROS);
        num_livros = 0;
        return;
    }
    num_livros = 0;
    while (fscanf(arq, "%d|%100[^|]|%80[^|]|%60[^|]|%d|%d|%d|%d\n",
                  &acervo[num_livros].codigo,
                  acervo[num_livros].titulo,
                  acervo[num_livros].autor,
                  acervo[num_livros].editora,
                  &acervo[num_livros].ano_publicacao,
                  &acervo[num_livros].num_exemplares,
                  &acervo[num_livros].exemplares_disponiveis,
                  &acervo[num_livros].emprestado_total) == 8) {
        num_livros++;
        if (num_livros >= MAX_LIVROS) break;
    }
    printf("[INFO] %d Livros carregados de %s.\n", num_livros, ARQ_LIVROS);
    fclose(arq);
}

// Salva dados de Livros
void salvarLivros() {
    FILE *arq = fopen(ARQ_LIVROS, "w");
    if (arq == NULL) {
        printf("[ERRO] Nao foi possivel salvar os livros em %s.\n", ARQ_LIVROS);
        return;
    }
    for (int i = 0; i < num_livros; i++) {
        fprintf(arq, "%d|%s|%s|%s|%d|%d|%d|%d\n",
                acervo[i].codigo,
                acervo[i].titulo,
                acervo[i].autor,
                acervo[i].editora,
                acervo[i].ano_publicacao,
                acervo[i].num_exemplares,
                acervo[i].exemplares_disponiveis,
                acervo[i].emprestado_total);
    }
    fclose(arq);
    printf("[INFO] Livros salvos com sucesso em %s.\n", ARQ_LIVROS);
}

// Carrega dados de Usuários
void carregarUsuarios() {
    FILE *arq = fopen(ARQ_USUARIOS, "r");
    if (arq == NULL) {
        printf("[INFO] Arquivo %s nao encontrado. Iniciando com lista de usuarios vazia.\n", ARQ_USUARIOS);
        num_usuarios = 0;
        return;
    }
    num_usuarios = 0;
    while (fscanf(arq, "%d|%100[^|]|%50[^|]|%15[^|]|%d/%d/%d\n",
                  &usuarios[num_usuarios].matricula,
                  usuarios[num_usuarios].nome,
                  usuarios[num_usuarios].curso,
                  usuarios[num_usuarios].telefone,
                  &usuarios[num_usuarios].dia,
                  &usuarios[num_usuarios].mes,
                  &usuarios[num_usuarios].ano) == 7) {
        num_usuarios++;
        if (num_usuarios >= MAX_USUARIOS) break;
    }
    printf("[INFO] %d Usuarios carregados de %s.\n", num_usuarios, ARQ_USUARIOS);
    fclose(arq);
}

// Salva dados de Usuários
void salvarUsuarios() {
    FILE *arq = fopen(ARQ_USUARIOS, "w");
    if (arq == NULL) {
        printf("[ERRO] Nao foi possivel salvar os usuarios em %s.\n", ARQ_USUARIOS);
        return;
    }
    for (int i = 0; i < num_usuarios; i++) {
        fprintf(arq, "%d|%s|%s|%s|%d/%d/%d\n",
                usuarios[i].matricula,
                usuarios[i].nome,
                usuarios[i].curso,
                usuarios[i].telefone,
                usuarios[i].dia,
                usuarios[i].mes,
                usuarios[i].ano);
    }
    fclose(arq);
    printf("[INFO] Usuarios salvos com sucesso em %s.\n", ARQ_USUARIOS);
}

// Carrega dados de Empréstimos
void carregarEmprestimos() {
    FILE *arq = fopen(ARQ_EMPRESTIMOS, "r");
    if (arq == NULL) {
        printf("[INFO] Arquivo %s nao encontrado. Iniciando com lista de emprestimos vazia.\n", ARQ_EMPRESTIMOS);
        num_emprestimos = 0;
        return;
    }
    num_emprestimos = 0;
    while (fscanf(arq, "%d|%d|%d|%d/%d/%d|%d/%d/%d|%15[^\n]\n",
                  &emprestimos[num_emprestimos].codigo_emprestimo,
                  &emprestimos[num_emprestimos].matricula_usuario,
                  &emprestimos[num_emprestimos].codigo_livro,
                  &emprestimos[num_emprestimos].dia_emp,
                  &emprestimos[num_emprestimos].mes_emp,
                  &emprestimos[num_emprestimos].ano_emp,
                  &emprestimos[num_emprestimos].dia_prev_dev,
                  &emprestimos[num_emprestimos].mes_prev_dev,
                  &emprestimos[num_emprestimos].ano_prev_dev,
                  emprestimos[num_emprestimos].status) == 10) {
        // Trim possível newline em status
        emprestimos[num_emprestimos].status[strcspn(emprestimos[num_emprestimos].status, "\n")] = 0;
        if (strcmp(emprestimos[num_emprestimos].status, "ATIVO") == 0 &&
            estaEmAtraso(emprestimos[num_emprestimos].dia_prev_dev, emprestimos[num_emprestimos].mes_prev_dev, emprestimos[num_emprestimos].ano_prev_dev)) {
            strcpy(emprestimos[num_emprestimos].status, "ATRASADO");
        }
        num_emprestimos++;
        if (num_emprestimos >= MAX_EMPRESTIMOS) break;
    }
    printf("[INFO] %d Emprestimos carregados de %s.\n", num_emprestimos, ARQ_EMPRESTIMOS);
    fclose(arq);
}

// Salva dados de Empréstimos
void salvarEmprestimos() {
    FILE *arq = fopen(ARQ_EMPRESTIMOS, "w");
    if (arq == NULL) {
        printf("[ERRO] Nao foi possivel salvar os emprestimos em %s.\n", ARQ_EMPRESTIMOS);
        return;
    }
    for (int i = 0; i < num_emprestimos; i++) {
        fprintf(arq, "%d|%d|%d|%d/%d/%d|%d/%d/%d|%s\n",
                emprestimos[i].codigo_emprestimo,
                emprestimos[i].matricula_usuario,
                emprestimos[i].codigo_livro,
                emprestimos[i].dia_emp,
                emprestimos[i].mes_emp,
                emprestimos[i].ano_emp,
                emprestimos[i].dia_prev_dev,
                emprestimos[i].mes_prev_dev,
                emprestimos[i].ano_prev_dev,
                emprestimos[i].status);
    }
    fclose(arq);
    printf("[INFO] Emprestimos salvos com sucesso em %s.\n", ARQ_EMPRESTIMOS);
}

// Faz backup dos arquivos, copiando-os (corrigido: usa copy em vez de rename)
void fazerBackup() {
    char data_str[20];
    int d, m, a;
    obterDataAtual(&d, &m, &a);
    sprintf(data_str, "_BK_%d%02d%02d.txt", a, m, d);

    // Backup Livros
    char nome_backup_livros[256];
    strcpy(nome_backup_livros, ARQ_LIVROS);
    strcat(nome_backup_livros, data_str);
    copyFile(ARQ_LIVROS, nome_backup_livros);

    // Backup Usuarios
    char nome_backup_usuarios[256];
    strcpy(nome_backup_usuarios, ARQ_USUARIOS);
    strcat(nome_backup_usuarios, data_str);
    copyFile(ARQ_USUARIOS, nome_backup_usuarios);

    // Backup Emprestimos
    char nome_backup_emprestimos[256];
    strcpy(nome_backup_emprestimos, ARQ_EMPRESTIMOS);
    strcat(nome_backup_emprestimos, data_str);
    copyFile(ARQ_EMPRESTIMOS, nome_backup_emprestimos);

    printf("\n[BACKUP] Backup Automatico Realizado com sucesso! (Arquivos copiados com sufixo %s)\n", data_str);
}

// Carrega todos os dados na inicialização
void inicializarSistema() {
    carregarLivros();
    carregarUsuarios();
    carregarEmprestimos();
}

// Salva todos os dados
void finalizarSistema() {
    salvarLivros();
    salvarUsuarios();
    salvarEmprestimos();
    fazerBackup(); // Requisito: Implementar backup automático dos dados
}

// --- FUNÇÕES DE CADASTRO (PARTE 3) ---

// Função para cadastrar livros
void cadastrarLivro() {
    if (num_livros >= MAX_LIVROS) {
        printf("Limite de livros atingido. Nao eh possivel cadastrar mais.\n");
        return;
    }

    Livro novo;

    // Código do livro (Validação de unicidade)
    int codigo_existe = 1;
    while (codigo_existe) {
        printf("Digite o Codigo do livro (inteiro): ");
        if (scanf("%d", &novo.codigo) != 1) {
            printf("Entrada invalida. Tente novamente.\n");
            while (getchar() != '\n'); // Limpa buffer
            continue;
        }
        codigo_existe = 0;
        for (int i = 0; i < num_livros; i++) {
            if (acervo[i].codigo == novo.codigo) {
                printf("Erro: Codigo ja cadastrado. Escolha outro.\n");
                codigo_existe = 1;
                break;
            }
        }
    }

    printf("Digite o Titulo (max 100): ");
    getchar(); // Consumir o \n pendente
    fgets(novo.titulo, 101, stdin);
    novo.titulo[strcspn(novo.titulo, "\n")] = 0; // Remove newline

    printf("Digite o Autor (max 80): ");
    fgets(novo.autor, 81, stdin);
    novo.autor[strcspn(novo.autor, "\n")] = 0;

    printf("Digite a Editora (max 60): ");
    fgets(novo.editora, 61, stdin);
    novo.editora[strcspn(novo.editora, "\n")] = 0;

    // Ano de publicação (Validação)
    do {
        printf("Digite o Ano de publicacao (1000-2025): ");
        if (scanf("%d", &novo.ano_publicacao) != 1 || novo.ano_publicacao > 2025 || novo.ano_publicacao < 1000) {
            printf("Ano invalido. Tente novamente.\n");
            while (getchar() != '\n');
        } else break;
    } while (1);

    // Número de exemplares (Validação)
    do {
        printf("Digite o Numero total de exemplares ( > 0 ): ");
        if (scanf("%d", &novo.num_exemplares) != 1 || novo.num_exemplares <= 0) {
            printf("Numero de exemplares deve ser maior que 0.\n");
            while (getchar() != '\n');
        } else break;
    } while (1);

    novo.exemplares_disponiveis = novo.num_exemplares;
    novo.emprestado_total = 0;

    acervo[num_livros] = novo;
    num_livros++;

    printf("\nLivro '%s' (Cod: %d) cadastrado com sucesso! Disponiveis: %d. Status: %s\n", novo.titulo, novo.codigo, novo.exemplares_disponiveis, getStatusLivro(novo.exemplares_disponiveis));
}

// Função para cadastrar usuários
void cadastrarUsuario() {
    if (num_usuarios >= MAX_USUARIOS) {
        printf("Limite de usuarios atingido. Nao eh possivel cadastrar mais.\n");
        return;
    }

    Usuario novo;

    // Matrícula (Validação de unicidade)
    int matricula_existe = 1;
    while (matricula_existe) {
        printf("Digite a Matricula do usuario (inteiro): ");
        if (scanf("%d", &novo.matricula) != 1) {
            printf("Entrada invalida. Tente novamente.\n");
            while (getchar() != '\n');
            continue;
        }
        matricula_existe = 0;
        for (int i = 0; i < num_usuarios; i++) {
            if (usuarios[i].matricula == novo.matricula) {
                printf("Erro: Matricula ja cadastrada. Escolha outra.\n");
                matricula_existe = 1;
                break;
            }
        }
    }

    printf("Digite o Nome completo (max 100): ");
    getchar(); // Consumir o \n pendente
    fgets(novo.nome, 101, stdin);
    novo.nome[strcspn(novo.nome, "\n")] = 0;

    printf("Digite o Curso (max 50): ");
    fgets(novo.curso, 51, stdin);
    novo.curso[strcspn(novo.curso, "\n")] = 0;

    // Telefone (Validação: só dígitos)
    int telefone_valido = 0;
    while (!telefone_valido) {
        printf("Digite o Telefone (max 15, apenas digitos): ");
        fgets(novo.telefone, 16, stdin);
        novo.telefone[strcspn(novo.telefone, "\n")] = 0;
        telefone_valido = 1;
        for (int i = 0; novo.telefone[i]; i++) {
            if (!isdigit(novo.telefone[i])) {
                printf("Telefone invalido (apenas digitos).\n");
                telefone_valido = 0;
                break;
            }
        }
    }

    // Data de cadastro (Usar data atual)
    obterDataAtual(&novo.dia, &novo.mes, &novo.ano);

    usuarios[num_usuarios] = novo;
    num_usuarios++;

    printf("\nUsuario '%s' (Mat: %d) cadastrado com sucesso na data %d/%d/%d.\n", novo.nome, novo.matricula, novo.dia, novo.mes, novo.ano);
}

// --- FUNÇÕES DE PESQUISA (PARTE 3) ---

// Pesquisa livros (por código, título ou autor)
void pesquisarLivros() {
    int opcao;
    printf("\n--- Pesquisa de Livros ---\n");
    printf("1. Pesquisar por Codigo\n");
    printf("2. Pesquisar por Titulo\n");
    printf("3. Pesquisar por Autor\n");
    printf("Escolha a opcao: ");
    if (scanf("%d", &opcao) != 1) {
        printf("Opcao invalida.\n");
        while (getchar() != '\n');
        return;
    }

    int encontrados = 0;
    char termo_pesquisa[101];
    char termo_lower[101];

    if (opcao == 1) {
        int codigo;
        printf("Digite o Codigo do livro: ");
        if (scanf("%d", &codigo) != 1) {
            printf("Codigo invalido.\n");
            while (getchar() != '\n');
            return;
        }
        printf("\n--- Resultados ---\n");
        for (int i = 0; i < num_livros; i++) {
            if (acervo[i].codigo == codigo) {
                printf("Codigo: %d | Titulo: %s | Autor: %s | Disponiveis: %d/%d | Status: %s\n",
                       acervo[i].codigo, acervo[i].titulo, acervo[i].autor, acervo[i].exemplares_disponiveis, acervo[i].num_exemplares, getStatusLivro(acervo[i].exemplares_disponiveis));
                encontrados++;
            }
        }
    } else if (opcao == 2 || opcao == 3) {
        printf("Digite o termo de pesquisa: ");
        getchar();
        fgets(termo_pesquisa, 101, stdin);
        termo_pesquisa[strcspn(termo_pesquisa, "\n")] = 0;
        strcpy(termo_lower, termo_pesquisa);
        toLowerStr(termo_lower);

        printf("\n--- Resultados ---\n");
        for (int i = 0; i < num_livros; i++) {
            char temp[101];
            if (opcao == 2) {
                strcpy(temp, acervo[i].titulo);
            } else {
                strcpy(temp, acervo[i].autor);
            }
            toLowerStr(temp);

            if (strstr(temp, termo_lower) != NULL) {
                printf("Codigo: %d | Titulo: %s | Autor: %s | Editora: %s | Disponiveis: %d/%d | Status: %s\n",
                       acervo[i].codigo, acervo[i].titulo, acervo[i].autor, acervo[i].editora, acervo[i].exemplares_disponiveis, acervo[i].num_exemplares, getStatusLivro(acervo[i].exemplares_disponiveis));
                encontrados++;
            }
        }
    } else {
        printf("Opcao invalida.\n");
        return;
    }

    if (encontrados == 0) {
        printf("Nenhum livro encontrado.\n");
    }
}

// Pesquisa usuários (por matrícula ou nome)
void pesquisarUsuarios() {
    int opcao;
    printf("\n--- Pesquisa de Usuarios ---\n");
    printf("1. Pesquisar por Matricula\n");
    printf("2. Pesquisar por Nome\n");
    printf("Escolha a opcao: ");
    if (scanf("%d", &opcao) != 1) {
        printf("Opcao invalida.\n");
        while (getchar() != '\n');
        return;
    }

    int encontrados = 0;
    char termo_pesquisa[101];
    char termo_lower[101];

    if (opcao == 1) {
        int matricula;
        printf("Digite a Matricula do usuario: ");
        if (scanf("%d", &matricula) != 1) {
            printf("Matricula invalida.\n");
            while (getchar() != '\n');
            return;
        }
        printf("\n--- Resultados ---\n");
        for (int i = 0; i < num_usuarios; i++) {
            if (usuarios[i].matricula == matricula) {
                printf("Matricula: %d | Nome: %s | Curso: %s | Tel: %s | Cadastro: %d/%d/%d\n",
                       usuarios[i].matricula, usuarios[i].nome, usuarios[i].curso, usuarios[i].telefone,
                       usuarios[i].dia, usuarios[i].mes, usuarios[i].ano);
                encontrados++;
            }
        }
    } else if (opcao == 2) {
        printf("Digite o termo de pesquisa: ");
        getchar();
        fgets(termo_pesquisa, 101, stdin);
        termo_pesquisa[strcspn(termo_pesquisa, "\n")] = 0;
        strcpy(termo_lower, termo_pesquisa);
        toLowerStr(termo_lower);

        printf("\n--- Resultados ---\n");
        for (int i = 0; i < num_usuarios; i++) {
            char temp[101];
            strcpy(temp, usuarios[i].nome);
            toLowerStr(temp);

            if (strstr(temp, termo_lower) != NULL) {
                printf("Matricula: %d | Nome: %s | Curso: %s | Tel: %s | Cadastro: %d/%d/%d\n",
                       usuarios[i].matricula, usuarios[i].nome, usuarios[i].curso, usuarios[i].telefone,
                       usuarios[i].dia, usuarios[i].mes, usuarios[i].ano);
                encontrados++;
            }
        }
    } else {
        printf("Opcao invalida.\n");
        return;
    }

    if (encontrados == 0) {
        printf("Nenhum usuario encontrado.\n");
    }
}

// --- FUNÇÕES DE EMPRÉSTIMO E DEVOLUÇÃO (PARTE 3) ---

// Função para realizar empréstimo
void realizarEmprestimo() {
    if (num_emprestimos >= MAX_EMPRESTIMOS) {
        printf("Limite de emprestimos atingido.\n");
        return;
    }
    
    int matricula_usuario;
    int codigo_livro;
    int idx_livro = -1;
    int idx_usuario = -1;

    // 1. Busca Usuário
    printf("Digite a Matricula do usuario: ");
    if (scanf("%d", &matricula_usuario) != 1) {
        printf("Matricula invalida.\n");
        while (getchar() != '\n');
        return;
    }
    for (int i = 0; i < num_usuarios; i++) {
        if (usuarios[i].matricula == matricula_usuario) {
            idx_usuario = i;
            break;
        }
    }
    if (idx_usuario == -1) {
        printf("Erro: Usuario com matricula %d nao encontrado.\n", matricula_usuario);
        return;
    }

    // 2. Busca Livro
    printf("Digite o Codigo do livro: ");
    if (scanf("%d", &codigo_livro) != 1) {
        printf("Codigo invalido.\n");
        while (getchar() != '\n');
        return;
    }
    for (int i = 0; i < num_livros; i++) {
        if (acervo[i].codigo == codigo_livro) {
            idx_livro = i;
            break;
        }
    }
    if (idx_livro == -1) {
        printf("Erro: Livro com codigo %d nao encontrado.\n", codigo_livro);
        return;
    }

    // 3. Verifica Disponibilidade
    if (acervo[idx_livro].exemplares_disponiveis <= 0) {
        printf("Erro: O livro '%s' nao possui exemplares disponiveis para emprestimo.\n", acervo[idx_livro].titulo);
        return;
    }

    // 4. Cria Empréstimo
    Emprestimo novo;
    novo.codigo_emprestimo = num_emprestimos + 1; // ID sequencial simples
    novo.matricula_usuario = matricula_usuario;
    novo.codigo_livro = codigo_livro;

    obterDataAtual(&novo.dia_emp, &novo.mes_emp, &novo.ano_emp);
    calcularDataDevolucao(novo.dia_emp, novo.mes_emp, novo.ano_emp,
                          &novo.dia_prev_dev, &novo.mes_prev_dev, &novo.ano_prev_dev);

    strcpy(novo.status, "ATIVO");

    // 5. Atualiza acervo e armazena
    acervo[idx_livro].exemplares_disponiveis--;
    acervo[idx_livro].emprestado_total++;

    emprestimos[num_emprestimos] = novo;
    num_emprestimos++;

    printf("\nEmprestimo realizado com sucesso! (Cod: %d)\n", novo.codigo_emprestimo);
    printf("Livro: %s | Usuario: %s\n", acervo[idx_livro].titulo, usuarios[idx_usuario].nome);
    printf("Data Emprestimo: %d/%d/%d\n", novo.dia_emp, novo.mes_emp, novo.ano_emp);
    printf("Data Prevista Devolucao: %d/%d/%d\n", novo.dia_prev_dev, novo.mes_prev_dev, novo.ano_prev_dev);
}

// Função para realizar devolução
void realizarDevolucao() {
    int codigo_emprestimo;
    int idx_emprestimo = -1;
    int idx_livro = -1;

    printf("Digite o Codigo do Emprestimo a ser devolvido: ");
    if (scanf("%d", &codigo_emprestimo) != 1) {
        printf("Codigo invalido.\n");
        while (getchar() != '\n');
        return;
    }

    // 1. Busca Empréstimo
    for (int i = 0; i < num_emprestimos; i++) {
        if (emprestimos[i].codigo_emprestimo == codigo_emprestimo) {
            idx_emprestimo = i;
            break;
        }
    }

    if (idx_emprestimo == -1) {
        printf("Erro: Emprestimo com codigo %d nao encontrado.\n", codigo_emprestimo);
        return;
    }

    // 2. Verifica Status
    if (strcmp(emprestimos[idx_emprestimo].status, "DEVOLVIDO") == 0) {
        printf("Erro: Este emprestimo (Cod: %d) ja foi devolvido.\n", codigo_emprestimo);
        return;
    }

    // 3. Verifica Atraso e Aplica Penalidade (Mensagem)
    if (estaEmAtraso(emprestimos[idx_emprestimo].dia_prev_dev, emprestimos[idx_emprestimo].mes_prev_dev, emprestimos[idx_emprestimo].ano_prev_dev)) {
        printf("\nATENCAO! O emprestimo (Cod: %d) esta em ATRASO.\n", codigo_emprestimo);
        printf("Data prevista de devolucao: %d/%d/%d\n", emprestimos[idx_emprestimo].dia_prev_dev, emprestimos[idx_emprestimo].mes_prev_dev, emprestimos[idx_emprestimo].ano_prev_dev);
        printf("Recomendada aplicacao de penalidade/multa (nao implementado neste sistema).\n");
    }

    // 4. Atualiza Status do Empréstimo
    strcpy(emprestimos[idx_emprestimo].status, "DEVOLVIDO");

    // 5. Atualiza Acervo
    for (int i = 0; i < num_livros; i++) {
        if (acervo[i].codigo == emprestimos[idx_emprestimo].codigo_livro) {
            idx_livro = i;
            acervo[i].exemplares_disponiveis++;
            break;
        }
    }

    printf("\nDevolucao registrada com sucesso! (Cod: %d)\n", codigo_emprestimo);
    if (idx_livro != -1) {
        printf("Livro '%s' recolocado no acervo. Disponiveis: %d. Status: %s\n", acervo[idx_livro].titulo, acervo[idx_livro].exemplares_disponiveis, getStatusLivro(acervo[idx_livro].exemplares_disponiveis));
    }
}

// Função de renovação de empréstimos (PARTE 5)
void renovarEmprestimo() {
    int codigo_emprestimo;
    int idx_emprestimo = -1;

    printf("Digite o Codigo do Emprestimo que deseja renovar: ");
    if (scanf("%d", &codigo_emprestimo) != 1) {
        printf("Codigo invalido.\n");
        while (getchar() != '\n');
        return;
    }

    // 1. Busca Empréstimo
    for (int i = 0; i < num_emprestimos; i++) {
        if (emprestimos[i].codigo_emprestimo == codigo_emprestimo) {
            idx_emprestimo = i;
            break;
        }
    }

    if (idx_emprestimo == -1) {
        printf("Erro: Emprestimo com codigo %d nao encontrado.\n", codigo_emprestimo);
        return;
    }

    // 2. Verifica Status
    if (strcmp(emprestimos[idx_emprestimo].status, "DEVOLVIDO") == 0) {
        printf("Erro: Este emprestimo ja foi devolvido e nao pode ser renovado.\n");
        return;
    }
    if (strcmp(emprestimos[idx_emprestimo].status, "ATRASADO") == 0) {
        printf("Erro: Emprestimos em ATRASO nao podem ser renovados. Primeiro, realize a devolucao.\n");
        return;
    }

    // 3. Calcula nova data de devolução (7 dias a partir da data ATUAL)
    int dia_atual, mes_atual, ano_atual;
    obterDataAtual(&dia_atual, &mes_atual, &ano_atual);

    calcularDataDevolucao(dia_atual, mes_atual, ano_atual,
                          &emprestimos[idx_emprestimo].dia_prev_dev,
                          &emprestimos[idx_emprestimo].mes_prev_dev,
                          &emprestimos[idx_emprestimo].ano_prev_dev);

    // 4. Atualiza a data de empréstimo
    emprestimos[idx_emprestimo].dia_emp = dia_atual;
    emprestimos[idx_emprestimo].mes_emp = mes_atual;
    emprestimos[idx_emprestimo].ano_emp = ano_atual;

    // 5. Garante status ATIVO
    strcpy(emprestimos[idx_emprestimo].status, "ATIVO");

    printf("\nEmprestimo (Cod: %d) renovado com sucesso!\n", codigo_emprestimo);
    printf("Nova data de Devolucao: %d/%d/%d\n", emprestimos[idx_emprestimo].dia_prev_dev, emprestimos[idx_emprestimo].mes_prev_dev, emprestimos[idx_emprestimo].ano_prev_dev);
}

// --- FUNÇÕES DE RELATÓRIOS (PARTE 3 & 5) ---

// Função para listar empréstimos ativos (e atrasados)
void listarEmprestimosAtivos() {
    int encontrados = 0;

    printf("\n--- Lista de Emprestimos ATIVOS/ATRASADOS ---\n");
    printf("----------------------------------------------------------------------------------------------------------------------------------\n");
    printf("| COD EMP | MAT USER | COD LIVRO | EMPRESTIMO | PREV. DEVOLUCAO | STATUS    | NOME DO USUARIO | TITULO DO LIVRO\n");
    printf("----------------------------------------------------------------------------------------------------------------------------------\n");

    for (int i = 0; i < num_emprestimos; i++) {
        if (strcmp(emprestimos[i].status, "ATIVO") == 0 || strcmp(emprestimos[i].status, "ATRASADO") == 0) {
            
            // 1. Atualiza Status para ATRASADO se necessário
            if (strcmp(emprestimos[i].status, "ATIVO") == 0 &&
                estaEmAtraso(emprestimos[i].dia_prev_dev, emprestimos[i].mes_prev_dev, emprestimos[i].ano_prev_dev)) {
                strcpy(emprestimos[i].status, "ATRASADO");
            }

            // Busca nome do usuário e título do livro para exibição
            char nome_usuario[101] = "Nao Encontrado";
            char titulo_livro[101] = "Nao Encontrado";

            for (int j = 0; j < num_usuarios; j++) {
                if (usuarios[j].matricula == emprestimos[i].matricula_usuario) {
                    strcpy(nome_usuario, usuarios[j].nome);
                    break;
                }
            }

            for (int j = 0; j < num_livros; j++) {
                if (acervo[j].codigo == emprestimos[i].codigo_livro) {
                    strcpy(titulo_livro, acervo[j].titulo);
                    break;
                }
            }

            printf("| %7d | %8d | %9d | %02d/%02d/%d | %02d/%02d/%d      | %-9s | %-15.15s | %-15.15s\n",
                   emprestimos[i].codigo_emprestimo,
                   emprestimos[i].matricula_usuario,
                   emprestimos[i].codigo_livro,
                   emprestimos[i].dia_emp, emprestimos[i].mes_emp, emprestimos[i].ano_emp,
                   emprestimos[i].dia_prev_dev, emprestimos[i].mes_prev_dev, emprestimos[i].ano_prev_dev,
                   emprestimos[i].status,
                   nome_usuario,
                   titulo_livro);

            encontrados++;
        }
    }
    printf("----------------------------------------------------------------------------------------------------------------------------------\n");

    if (encontrados == 0) {
        printf("Nenhum emprestimo ativo ou atrasado no momento.\n");
    } else {
        printf("Total de emprestimos ativos/atrasados: %d\n", encontrados);
    }
}

// Relatório de livros mais emprestados (PARTE 5)
void relatorioLivrosMaisEmprestados() {
    if (num_livros == 0) {
        printf("Nao ha livros no acervo.\n");
        return;
    }

    // 1. Cria um array temporário de Livro para poder ordenar
    Livro temp_acervo[MAX_LIVROS];
    memcpy(temp_acervo, acervo, sizeof(Livro) * num_livros);

    // 2. Ordenação por total de empréstimos (Bubble Sort Simples)
    for (int i = 0; i < num_livros - 1; i++) {
        for (int j = 0; j < num_livros - i - 1; j++) {
            if (temp_acervo[j].emprestado_total < temp_acervo[j + 1].emprestado_total) {
                Livro temp = temp_acervo[j];
                temp_acervo[j] = temp_acervo[j + 1];
                temp_acervo[j + 1] = temp;
            }
        }
    }

    // 3. Exibição do relatório (Top 10 ou todos, se for menos que 10)
    int limite = (num_livros < 10) ? num_livros : 10;
    
    printf("\n--- TOP 10 Livros Mais Emprestados ---\n");
    printf("--------------------------------------------------------------------------------\n");
    printf("| RANK | CODIGO | TOTAL EMPRESTIMOS | TITULO (MAX 40)                       \n");
    printf("--------------------------------------------------------------------------------\n");

    int temEmprestimos = 0;
    for (int i = 0; i < limite; i++) {
        if (temp_acervo[i].emprestado_total > 0) {
            printf("| %-4d | %-6d | %-17d | %-40.40s\n",
                   i + 1,
                   temp_acervo[i].codigo,
                   temp_acervo[i].emprestado_total,
                   temp_acervo[i].titulo);
            temEmprestimos = 1;
        }
    }
    printf("--------------------------------------------------------------------------------\n");
    if (!temEmprestimos) {
        printf("Nao ha emprestimos registrados.\n");
    }
}

// Relatório de usuários com empréstimos em atraso (PARTE 5)
void relatorioUsuariosEmAtraso() {
    int encontrados = 0;
    int matriculas_atrasadas[MAX_USUARIOS] = {0}; // Usado como conjunto (hash map simples)

    printf("\n--- Usuarios com Emprestimos em ATRASO ---\n");

    // 1. Percorre todos os empréstimos e identifica ATRASOS
    for (int i = 0; i < num_emprestimos; i++) {
        if (strcmp(emprestimos[i].status, "ATIVO") == 0) {
            if (estaEmAtraso(emprestimos[i].dia_prev_dev, emprestimos[i].mes_prev_dev, emprestimos[i].ano_prev_dev)) {
                strcpy(emprestimos[i].status, "ATRASADO");
            }
        }

        if (strcmp(emprestimos[i].status, "ATRASADO") == 0) {
            // Marca a matrícula como atrasada
            for (int j = 0; j < num_usuarios; j++) {
                if (usuarios[j].matricula == emprestimos[i].matricula_usuario) {
                    matriculas_atrasadas[j] = 1; // Marca o índice do usuário
                    break;
                }
            }
        }
    }

    // 2. Exibe os usuários marcados
    printf("----------------------------------------------------------------\n");
    printf("| MATRICULA | NOME DO USUARIO (MAX 30) | TELEFONE\n");
    printf("----------------------------------------------------------------\n");

    for (int i = 0; i < num_usuarios; i++) {
        if (matriculas_atrasadas[i] == 1) {
            printf("| %-9d | %-30.30s | %-15s\n",
                   usuarios[i].matricula,
                   usuarios[i].nome,
                   usuarios[i].telefone);
            encontrados++;
        }
    }
    printf("----------------------------------------------------------------\n");

    if (encontrados == 0) {
        printf("Nenhum usuario com emprestimo em atraso encontrado.\n");
    } else {
        printf("Total de usuarios em atraso: %d\n", encontrados);
        printf("\nConsulte a lista de Emprestimos Ativos (Opcao 4.1) para detalhes dos livros.\n");
    }
}

// Função de busca avançada de livros (múltiplos critérios) (PARTE 5)
void buscaAvancadaLivros() {
    int ano_min = 0, ano_max = 9999;
    char autor[81] = "", titulo[101] = "";
    int disponiveis_min = -1; // -1 significa "não considerar"

    printf("\n--- Busca Avancada de Livros ---\n");

    // 1. Coleta de Critérios
    printf("Autor (deixe em branco para ignorar): ");
    getchar();
    fgets(autor, 81, stdin);
    autor[strcspn(autor, "\n")] = 0;

    printf("Titulo (deixe em branco para ignorar): ");
    fgets(titulo, 101, stdin);
    titulo[strcspn(titulo, "\n")] = 0;

    printf("Ano de publicacao MINIMO (0 para ignorar): ");
    scanf("%d", &ano_min);

    printf("Ano de publicacao MAXIMO (9999 para ignorar): ");
    scanf("%d", &ano_max);

    printf("Exemplares Disponiveis MINIMO (-1 para ignorar): ");
    scanf("%d", &disponiveis_min);

    // Converte os termos de busca para minúsculas
    char autor_lower[81], titulo_lower[101];
    strcpy(autor_lower, autor);
    strcpy(titulo_lower, titulo);
    toLowerStr(autor_lower);
    toLowerStr(titulo_lower);

    // 2. Processamento da Busca
    int encontrados = 0;
    printf("\n--- Resultados da Busca Avancada ---\n");
    printf("------------------------------------------------------------------------------------------------------\n");
    printf("| CODIGO | TITULO (MAX 40) | AUTOR (MAX 25) | ANO | TOTAL | DISP. | STATUS\n");
    printf("------------------------------------------------------------------------------------------------------\n");

    for (int i = 0; i < num_livros; i++) {
        // Cópia para comparação (case-insensitive)
        char current_autor_lower[81];
        char current_titulo_lower[101];

        strcpy(current_autor_lower, acervo[i].autor);
        strcpy(current_titulo_lower, acervo[i].titulo);
        toLowerStr(current_autor_lower);
        toLowerStr(current_titulo_lower);

        // Verifica critérios
        int match_autor = (strlen(autor_lower) == 0 || strstr(current_autor_lower, autor_lower) != NULL);
        int match_titulo = (strlen(titulo_lower) == 0 || strstr(current_titulo_lower, titulo_lower) != NULL);
        int match_ano = (acervo[i].ano_publicacao >= ano_min && acervo[i].ano_publicacao <= ano_max);
        int match_disp = (disponiveis_min == -1 || acervo[i].exemplares_disponiveis >= disponiveis_min);

        if (match_autor && match_titulo && match_ano && match_disp) {
            printf("| %-6d | %-40.40s | %-25.25s | %-3d | %-5d | %-5d | %-10s\n",
                   acervo[i].codigo,
                   acervo[i].titulo,
                   acervo[i].autor,
                   acervo[i].ano_publicacao,
                   acervo[i].num_exemplares,
                   acervo[i].exemplares_disponiveis,
                   getStatusLivro(acervo[i].exemplares_disponiveis));
            encontrados++;
        }
    }
    printf("------------------------------------------------------------------------------------------------------\n");

    if (encontrados == 0) {
        printf("Nenhum livro encontrado com os criterios especificados.\n");
    } else {
        printf("Total de livros encontrados: %d\n", encontrados);
    }
}

// --- MENUS E CONTROLE DE FLUXO (PARTE 2) ---

void menuCadastro() {
    int opcao;
    do {
        printf("\n--- Submenu de Cadastro ---\n");
        printf("1. Cadastrar Livro\n");
        printf("2. Cadastrar Usuario\n");
        printf("0. Voltar ao Menu Principal\n");
        printf("Escolha uma opcao: ");

        if (scanf("%d", &opcao) != 1) {
            printf("Opcao invalida. Digite um numero.\n");
            while (getchar() != '\n'); // Limpa buffer
            opcao = -1; // Garante que repita o loop
            continue;
        }

        switch (opcao) {
            case 1:
                cadastrarLivro();
                break;
            case 2:
                cadastrarUsuario();
                break;
            case 0:
                printf("Retornando ao Menu Principal.\n");
                break;
            default:
                printf("Opcao nao reconhecida. Tente novamente.\n");
        }
    } while (opcao != 0);
}

void menuPesquisa() {
    int opcao;
    do {
        printf("\n--- Submenu de Pesquisa ---\n");
        printf("1. Pesquisar Livros (Codigo/Titulo/Autor)\n");
        printf("2. Pesquisar Usuarios (Matricula/Nome)\n");
        printf("3. Busca Avancada de Livros (Multi-criterios)\n");
        printf("0. Voltar ao Menu Principal\n");
        printf("Escolha uma opcao: ");

        if (scanf("%d", &opcao) != 1) {
            printf("Opcao invalida. Digite um numero.\n");
            while (getchar() != '\n');
            opcao = -1;
            continue;
        }

        switch (opcao) {
            case 1:
                pesquisarLivros();
                break;
            case 2:
                pesquisarUsuarios();
                break;
            case 3:
                buscaAvancadaLivros();
                break;
            case 0:
                printf("Retornando ao Menu Principal.\n");
                break;
            default:
                printf("Opcao nao reconhecida. Tente novamente.\n");
        }
    } while (opcao != 0);
}

void menuEmprestimos() {
    int opcao;
    do {
        printf("\n--- Submenu de Emprestimos ---\n");
        printf("1. Realizar Emprestimo\n");
        printf("2. Realizar Devolucao\n");
        printf("3. Renovar Emprestimo\n");
        printf("4. Listar Emprestimos Ativos/Atrasados\n");
        printf("0. Voltar ao Menu Principal\n");
        printf("Escolha uma opcao: ");

        if (scanf("%d", &opcao) != 1) {
            printf("Opcao invalida. Digite um numero.\n");
            while (getchar() != '\n');
            opcao = -1;
            continue;
        }

        switch (opcao) {
            case 1:
                realizarEmprestimo();
                break;
            case 2:
                realizarDevolucao();
                break;
            case 3:
                renovarEmprestimo();
                break;
            case 4:
                listarEmprestimosAtivos();
                break;
            case 0:
                printf("Retornando ao Menu Principal.\n");
                break;
            default:
                printf("Opcao nao reconhecida. Tente novamente.\n");
        }
    } while (opcao != 0);
}

void menuRelatorios() {
    int opcao;
    do {
        printf("\n--- Submenu de Relatorios ---\n");
        printf("1. Livros Mais Emprestados (Ranking)\n");
        printf("2. Usuarios com Emprestimos em Atraso\n");
        printf("0. Voltar ao Menu Principal\n");
        printf("Escolha uma opcao: ");

        if (scanf("%d", &opcao) != 1) {
            printf("Opcao invalida. Digite um numero.\n");
            while (getchar() != '\n');
            opcao = -1;
            continue;
        }

        switch (opcao) {
            case 1:
                relatorioLivrosMaisEmprestados();
                break;
            case 2:
                relatorioUsuariosEmAtraso();
                break;
            case 0:
                printf("Retornando ao Menu Principal.\n");
                break;
            default:
                printf("Opcao nao reconhecida. Tente novamente.\n");
        }
    } while (opcao != 0);
}

int main() {
    // Inicialização do sistema: Carrega dados dos arquivos
    inicializarSistema();

    int opcao_principal;
    do {
        printf("\n============================================\n");
        printf("  SISTEMA DE GERENCIAMENTO DE BIBLIOTECA (C)  \n");
        printf("============================================\n");
        printf("1. Cadastro (Livros e Usuarios)\n");
        printf("2. Pesquisa (Livros e Usuarios)\n");
        printf("3. Emprestimos e Devolucoes\n");
        printf("4. Relatorios\n");
        printf("0. Sair e Salvar Dados\n");
        printf("--------------------------------------------\n");
        printf("Escolha uma opcao: ");

        if (scanf("%d", &opcao_principal) != 1) {
            printf("Opcao invalida. Digite um numero de 0 a 4.\n");
            while (getchar() != '\n'); // Limpa buffer
            continue;
        }

        switch (opcao_principal) {
            case 1:
                menuCadastro();
                break;
            case 2:
                menuPesquisa();
                break;
            case 3:
                menuEmprestimos();
                break;
            case 4:
                menuRelatorios();
                break;
            case 0:
                printf("\nSalvando dados e encerrando o sistema...\n");
                finalizarSistema();
                break;
            default:
                printf("Opcao invalida. Por favor, escolha novamente.\n");
        }
    } while (opcao_principal != 0);

    return 0;
}

/*
MANUAL DO USUÁRIO

1. Inicialização: Ao executar, o sistema carrega dados de livros.txt, usuarios.txt e emprestimos.txt. Se não existirem, inicia vazio.

2. Menu Principal:
   - 1: Cadastro - Submenu para adicionar livros ou usuários. Digite dados solicitados; validações impedem erros (ex.: código duplicado).
   - 2: Pesquisa - Submenu para buscar livros (por código/título/autor, case-insensitive) ou usuários (por matrícula/nome). Mostra resultados em tabela.
   - 3: Empréstimos - Submenu para emprestar (verifica disponibilidade), devolver (verifica atraso), renovar (só se ativo) ou listar ativos/atrasados.
   - 4: Relatórios - Submenu para ranking de livros mais emprestados ou usuários em atraso.
   - 0: Sair - Salva dados e faz backup (cópias com sufixo _BK_YYYYMMDD.txt).

3. Exemplos de Uso:
   - Cadastro Livro: Menu 1 > 1, digite código único, título etc.
   - Empréstimo: Menu 3 > 1, digite matrícula e código válidos; data automática, devolução em 7 dias.
   - Busca Avançada: Menu 2 > 3, filtre por autor/título/ano/disponíveis; resultados detalhados.
   - Relatórios: Menu 4 > 1 mostra top 10 livros por empréstimos.

4. Observações:
   - Datas usam sistema local; atrasos atualizados automaticamente.
   - Limites: 500 livros, 300 usuários, 1000 empréstimos.
   - Erros: Mensagens claras; entradas inválidas repetem prompt.
   - Backup: Cópias automáticas ao sair; originais preservados.

Para dúvidas, consulte o código comentado.
*/