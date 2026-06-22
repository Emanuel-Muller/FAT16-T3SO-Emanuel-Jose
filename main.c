//cd processos para entrar na pasta certa
//gcc -Wall -Wextra main.c fat16.c -o fat16 para rodar
//./fat16 para rodar
#include "fat16.h"

#include <stdio.h>

int main()
{
    FAT16 fat;

    if(!fat16_open(
        &fat,
        "disco1.img"))
    {
        printf(
            "Erro abrindo imagem\n");
        return 1;
    }

    int op;

    do
    {
        printf("\n");
        printf("1 - Informacoes\n");
        printf("2 - Listar arquivos\n");
        printf("3 - Mostrar atributos\n");
        printf("4 - Mostrar conteudo\n");
        printf("5 - Renomear\n");
        printf("6 - Remover\n");
        printf("7 - Inserir arquivo\n");
        printf("0 - Sair\n");

        scanf("%d",&op);

        if(op==1)
        {
            fat16_printInfo(
                &fat);
        }

        else if(op==2)
        {
            fat16_listFiles(
                &fat);
        }

        else if(op==3)
        {
            char nome[50];

            printf(
                "Arquivo: ");

            scanf("%s",nome);

            DirectoryEntry *e =
                fat16_findFile(
                    &fat,
                    nome);

            if(e)
                fat16_showAttributes(e);
            else
                printf(
                    "Nao encontrado\n");
        }

        else if(op==4)
        {
            char nome[50];

            printf(
                "Arquivo: ");

            scanf("%s",
                  nome);

            DirectoryEntry *e =
                fat16_findFile(
                    &fat,
                    nome);

            if(e)
                fat16_showContent(
                    &fat,
                    e);
            else
                printf(
                    "Nao encontrado\n");
        }
        else if(op==5)
{
    char antigo[50];
    char novo[50];

    printf("Arquivo atual: ");
    scanf("%s", antigo);

    printf("Novo nome: ");
    scanf("%s", novo);

    if(
        fat16_renameFile(
            &fat,
            antigo,
            novo))
    {
        printf("Renomeado com sucesso\n");
    }
    else
    {
        printf("Arquivo nao encontrado\n");
    }
}
else if(op==6)
{
    char nome[50];

    printf("Arquivo: ");
    scanf("%s", nome);

    if(
        fat16_deleteFile(
            &fat,
            nome))
    {
        printf(
            "Arquivo removido\n");
    }
    else
    {
        printf(
            "Arquivo nao encontrado\n");
    }
}
else if(op==7)
{
    char nome[100];

    printf(
        "Arquivo externo: ");

    scanf("%s", nome);

    if(
        fat16_insertFile(
            &fat,
            nome))
    {
        printf(
            "Arquivo inserido\n");
    }
    else
    {
        printf(
            "Falha ao inserir\n");
    }
}
    } while(op!=0);

    fat16_close(&fat);

    return 0;
}