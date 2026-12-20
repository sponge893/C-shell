/*----------------------------------------------------------------------------
 *  簡易版シェル
 *--------------------------------------------------------------------------*/

/*
 *  インクルードファイル
 */

#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>
#include <dirent.h>
#include <unistd.h>
#include <fcntl.h>

/*
 *  定数の定義
 */

#define BUFLEN    1024     /* コマンド用のバッファの大きさ */
#define MAXARGNUM  256     /* 最大の引数の数 */
#define MAXPATH     100    /*the maximam num of path name*/
#define HISMAX      32
#define PROLEN      100
#define ALILEN      50
#define ARGWORDS    30
/*
 *  ローカルプロトタイプ宣言
 */

typedef struct STACK{
    char path[MAXPATH][BUFLEN];
    int tail;
} STACK_D;

typedef struct HISTORY{
    char com[HISMAX][BUFLEN];
    int tail;
} HISTORY_C;

typedef struct ALIAS{
    char alias_words[ALILEN][2][ARGWORDS];
    int tail;
} ALIAS;

int precom_key = 0;




int parse(char [], char *[]);
void execute_command(char *[], int);
void cd(char *[]);
void pushd(STACK_D *dir);
void dirs(STACK_D dir);
void popd(STACK_D *dir);
void history(HISTORY_C his);
void precom(HISTORY_C his,char []);
void search_com(HISTORY_C his,char *[],char []);
void wild_card(char *wild);
void alias(ALIAS *ali,char *[]);
void unalias(ALIAS *ali,char *[]);
int redirect(char **red);

/*----------------------------------------------------------------------------
 *
 *  関数名   : main
 *
 *  作業内容 : シェルのプロンプトを実現する
 *
 *  引数     :
 *
 *  返り値   :
 *
 *  注意     :
 *
 *--------------------------------------------------------------------------*/

int main(int argc, char *argv[])
{
    char command_buffer[BUFLEN]; /* コマンド用のバッファ */
    char *args[MAXARGNUM];       /* 引数へのポインタの配列 */
    int command_status;          /* コマンドの状態を表す
                                    command_status = 0 : フォアグラウンドで実行
                                    command_status = 1 : バックグラウンドで実行
                                    command_status = 2 : シェルの終了
                                    command_status = 3 : 何もしない */
    STACK_D dir;
    HISTORY_C his;
    ALIAS ali;
    dir.tail = -1;
    his.tail = -1;
    ali.tail = -1;
    char prompt[PROLEN] = "Command :";
    /*
     *  無限にループする
     */

    for(;;) {

        /*
         *  プロンプトを表示する
         */

        printf("%s ",prompt);

        /*
         *  標準入力から１行を command_buffer へ読み込む
         *  入力が何もなければ改行を出力してプロンプト表示へ戻る
         */
        if(!precom_key){
            if(fgets(command_buffer, BUFLEN, stdin) == NULL) {
                if(feof(stdin)) {
                    printf("done.\n");
                    break;
                }
                else{
                    printf("\n");
                    continue;
                }
            }
            if(!isatty(STDIN_FILENO)) printf("%s",command_buffer);
        }else {
            printf("%s",command_buffer);
        }
        if(precom_key) precom_key = 0;

        char *wild;
        if((wild = strchr(command_buffer,'*')) != NULL){
            wild_card(wild);
        }

        /*
         *  入力されたバッファ内のコマンドを解析する
         *
         *  返り値はコマンドの状態
         */

        command_status = parse(command_buffer, args);
        for(int i = 0;i <= ali.tail;i++){
            if(!strcmp(ali.alias_words[i][0],args[0])){
                memmove(args[0],ali.alias_words[i][1],strlen(ali.alias_words[i][1]) + 1);
                break;
            }
        }

        /*
         *  終了コマンドならばプログラムを終了
         *  引数が何もなければプロンプト表示へ戻る
         */

        if(command_status == 2) {
            printf("done.\n");
            exit(EXIT_SUCCESS);
        } else if(command_status == 3) {
            continue;
        }

        /*
         *  コマンドを実行する
         */
        int redirect_key = 0;
        int inout;
        int back;
        char **red = args;
        while(*red != NULL){
            if(!(strcmp(*red,"<")) || !(strcmp(*red,">"))){
                if(!(strcmp(*red,"<"))) inout = 1;
                redirect_key =  1;
                back = redirect(red);
                break;
            }
            red ++;
        }

        char **test = args;
        int argc=-1;
        for(;*test != NULL;test++) argc++;
        
        if(!strcmp(*args,"cd")){
            if(argc >= 2) printf("%s: too many arguments\n",*args);
            else cd(args);
        }else if(!strcmp(*args,"pushd")){
            if(argc >= 1) printf("%s: too many arguments\n",*args);
            else pushd(&dir);
        }else if(!strcmp(*args,"dirs")){
            if(argc >= 1) printf("%s: too many arguments\n",*args);
            else dirs(dir);
        }else if(!strcmp(*args,"popd")){
            if(argc >= 1) printf("%s: too many arguments\n",*args);
            else popd(&dir);
        }else if(!strcmp(*args,"history")){
            if(argc >= 1) printf("%s: too many arguments\n",*args);
            else history(his);
        }else if(!strcmp(*args,"!!")){
            if(argc >= 1) printf("%s: too many arguments\n",*args);
            else precom(his,command_buffer);
        }else if((*args)[0] == '!' && (*args)[1] != '\0'){
            if(argc >= 1) printf("%s: too many arguments\n",*args);
            else search_com(his,args,command_buffer);
        }else if(!strcmp(*args,"prompt")){
            if(argc >= 2) printf("%s: too many arguments\n",*args);
            else{
                if((args[1]) != NULL) strcpy(prompt,args[1]);
                else strcpy(prompt,"Command :");
            }
        }else if(!strcmp(*args,"alias")){
            if(argc >= 3) printf("%s: too many arguments\n",*args);
            else alias(&ali,args);
        }else if(!strcmp(*args,"unalias")){
            if(argc >= 2) printf("%s: too many arguments\n",*args);
            else unalias(&ali,args);
        }
        else execute_command(args, command_status);
        
        if(redirect_key){
            if(inout == 1) dup2(back,STDIN_FILENO);
            else dup2(back,STDOUT_FILENO);
        }
        if(!precom_key){
            if(his.tail == HISMAX-1){
                for(int i = 0;i < HISMAX - 1;i++) strcpy(his.com[i],his.com[i+1]);
            }else his.tail++;
            strcpy(his.com[his.tail],"");
            for(int i = 0;args[i] != NULL;i++){
                if(i != 0) strcat(his.com[his.tail]," ");
                strcat(his.com[his.tail],args[i]);
            }
        }
                
    }

    return 0;
}

/*----------------------------------------------------------------------------
 *
 *  関数名   : parse
 *
 *  作業内容 : バッファ内のコマンドと引数を解析する
 *
 *  引数     :
 *
 *  返り値   : コマンドの状態を表す :
 *                0 : フォアグラウンドで実行
 *                1 : バックグラウンドで実行
 *                2 : シェルの終了
 *                3 : 何もしない
 *
 *  注意     :
 *
 *--------------------------------------------------------------------------*/

int parse(char buffer[],        /* バッファ */
          char *args[])         /* 引数へのポインタ配列 */
{
    int arg_index;   /* 引数用のインデックス */
    int status;   /* コマンドの状態を表す */

    /*
     *  変数の初期化
     */

    arg_index = 0;
    status = 0;

    /*
     *  バッファ内の最後にある改行をヌル文字へ変更
     */

    *(buffer + (strlen(buffer) - 1)) = '\0';

    /*
     *  バッファが終了を表すコマンド（"exit"）ならば
     *  コマンドの状態を表す返り値を 2 に設定してリターンする
     */

    if(strcmp(buffer, "exit") == 0) {

        status = 2;
        return status;
    }

    /*
     *  バッファ内の文字がなくなるまで繰り返す
     *  （ヌル文字が出てくるまで繰り返す）
     */

    while(*buffer != '\0') {

        /*
         *  空白類（空白とタブ）をヌル文字に置き換える
         *  これによってバッファ内の各引数が分割される
         */

        while(*buffer == ' ' || *buffer == '\t') {
            *(buffer++) = '\0';
        }

        /*
         * 空白の後が終端文字であればループを抜ける
         */

        if(*buffer == '\0') {
            break;
        }

        /*
         *  空白部分は読み飛ばされたはず
         *  buffer は現在は arg_index + 1 個めの引数の先頭を指している
         *
         *  引数の先頭へのポインタを引数へのポインタ配列に格納する
         */

        args[arg_index] = buffer;
        ++arg_index;

        /*
         *  引数部分を読み飛ばす
         *  （ヌル文字でも空白類でもない場合に読み進める）
         */

        while((*buffer != '\0') && (*buffer != ' ') && (*buffer != '\t')) {
            ++buffer;
        }
    }

    /*
     *  最後の引数の次にはヌルへのポインタを格納する
     */

    args[arg_index] = NULL;

    /*
     *  最後の引数をチェックして "&" ならば
     *
     *  "&" を引数から削る
     *  コマンドの状態を表す status に 1 を設定する
     *
     *  そうでなければ status に 0 を設定する
     */

    if(arg_index > 0 && strcmp(args[arg_index - 1], "&") == 0) {

        --arg_index;
        args[arg_index] = '\0';
        status = 1;

    } else {

        status = 0;

    }

    /*
     *  引数が何もなかった場合
     */

    if(arg_index == 0) {
        status = 3;
    }

    /*
     *  コマンドの状態を返す
     */

    return status;
}

/*----------------------------------------------------------------------------
 *
 *  関数名   : execute_command
 *
 *  作業内容 : 引数として与えられたコマンドを実行する
 *             コマンドの状態がフォアグラウンドならば、コマンドを
 *             実行している子プロセスの終了を待つ
 *             バックグラウンドならば子プロセスの終了を待たずに
 *             main 関数に返る（プロンプト表示に戻る）
 *
 *  引数     :
 *
 *  返り値   :
 *
 *  注意     :
 *
 *--------------------------------------------------------------------------*/

void execute_command(char *args[],    /* 引数の配列 */
                     int command_status)     /* コマンドの状態 */
{
    int pid;      /* プロセスＩＤ */
    int status;   /* 子プロセスの終了ステータス */

    /*
     *  子プロセスを生成する
     *
     *  生成できたかを確認し、失敗ならばプログラムを終了する
     */

    pid = fork();
    if(pid == -1){
        perror("fork failed");
        exit(1);
    }

    /*
     *  子プロセスの場合には引数として与えられたものを実行する
     *
     *  引数の配列は以下を仮定している
     *  ・第１引数には実行されるプログラムを示す文字列が格納されている
     *  ・引数の配列はヌルポインタで終了している
     */

    if(pid == 0){
        execvp(*args,args);
        perror(*args);
        _exit(1);
    }

    /*
     *  コマンドの状態がバックグラウンドなら関数を抜ける
     *

    
        if(command_status == 1){
            return;
        }

        /*
        *  ここにくるのはコマンドの状態がフォアグラウンドの場合
        *
        *  親プロセスの場合に子プロセスの終了を待つ
        */

        if(command_status == 0){
            pid = wait(&status);
        }

    return;
}



void cd(char *args[]){
    if(*++args == NULL){
        *args = getenv("HOME");
    }
    
    if(chdir(*args) == -1){
        perror(*args);
    }
    
}

void pushd(STACK_D *dir){
    char wd[BUFLEN];
    if(dir->tail == MAXPATH - 1){
        printf("stack is full\n");
        return;
    }

    if(getcwd(wd,sizeof(wd)) == NULL){
        perror("getcwd failed");
        exit(1);
    }

    dir->tail = dir->tail + 1;
    strcpy(dir->path[dir->tail],wd);

}

void dirs(STACK_D dir){
    for(int i = dir.tail;i >= 0;i--) printf("%s\n",dir.path[i]);
}

void popd(STACK_D *dir){
    if(dir->tail != -1){
        if(chdir(dir->path[dir->tail]) == -1){
            perror(dir->path[dir->tail]);
        }else dir->tail = dir->tail - 1;
    }
}


void history(HISTORY_C his){
    for(int i = 0;i <= his.tail;i++) printf("%d     %s\n",i+1,his.com[i]);
}

void precom(HISTORY_C his,char buffer[]){
    if(his.tail != -1 && strcmp(his.com[his.tail],"!!")){
        precom_key = 1;
        strcpy(buffer,his.com[his.tail]);
        buffer[strlen(buffer) + 1] = '\0';
        buffer[strlen(buffer)] = '\n';
    }
}

void search_com(HISTORY_C his,char *args[],char buffer[]){
    char words[BUFLEN];
    strcpy(words,*args + 1);


        int ten=0,one=0,sum=0;
        if('0' <= words[0] && words[0] <= '9'){
            one = words[0] - '0';
            if(words[1] != '\0' && ('0' <= words[1] && words[1] <= '9')){
                ten = words[0] - '0';
                one = words[1] - '0';
            }else if(words[1] != '\0' && ('0' > words[1] || words[1] > '9')){
                printf("!n:please input just a number\n");
                return;
            }
            if(words[2] != '\0'){
                printf("!n:out of range\n");
                return;
            }
            sum = ten * 10 + one;
            if(1 <= sum && sum <= his.tail+1){
                precom_key = 1;
                strcpy(buffer,his.com[sum-1]);
                buffer[strlen(buffer) + 1] = '\0';
                buffer[strlen(buffer)] = '\n';
                return;
            }else{
                printf("!n:out of range\n");
                return;
            }
        }

        if(words[0] == '-'){
            if(words[1] != '\0' && '0'<= words[1] && words[1] <= '9'){
                one = words[1] - '0';
                if(words[2] != '\0' && ('0' <= words[2] && words[2] <= '9')){
                    ten = words[1] - '0';
                    one = words[2] - '0';
                }else if(words[2] != '\0' && ('0' > words[2] || words[2] > '9')){
                    printf("!-n:please input just a number\n");
                    return;
                }
                if(words[3] != '\0'){
                    printf("!-n:out of range\n");
                    return;
                }
                sum = ten * 10 + one;
                if(1 <= sum && sum <= his.tail+1){
                    precom_key = 1;
                    strcpy(buffer,his.com[his.tail - sum + 1]);
                    buffer[strlen(buffer) + 1] = '\0';
                    buffer[strlen(buffer)] = '\n';
                    return;
                }else{
                    printf("!-n:out of range\n");
                    return;
                }
            }
        }

    int i,j;
    for(i = his.tail;i >= 0;i--){
        for(j = 0;j < strlen(words) && j < strlen(his.com[i]);j++){
            if(words[j] != his.com[i][j]) break;
        }
        if(j == strlen(words)) break;
    }
    if(i >= 0){
        precom_key = 1;
        strcpy(buffer,his.com[i]);
        buffer[strlen(buffer) + 1] = '\0';
        buffer[strlen(buffer)] = '\n';
    }else printf("error:command not found\n");
}

    void wild_card(char *wild){
        DIR *dfd;
        struct dirent *dp;
        if((dfd = opendir(".")) == NULL){
            fprintf(stderr, "list_contents:can't open .\n");
            return;
        }
        
        char filenames[BUFLEN] = "";
        while((dp = readdir(dfd)) != NULL){
            if(dp->d_type == DT_REG){
                strcat(filenames,dp->d_name);
                strcat(filenames," ");
            }
        }
        memmove(wild + strlen(filenames),wild + 1,strlen(wild + 1) + 1);
        memmove(wild,filenames,strlen(filenames));
    }

    void alias(ALIAS *ali,char *args[]){
        if(args[1] == NULL){
            for(int i = 0;i <= ali->tail;i++){
                    printf("%s %s\n",ali->alias_words[i][0],ali->alias_words[i][1]);
            }
        }else{
            if(args[2] == NULL) printf("error: needs second argument\n");
            else{
                ali->tail = ali->tail + 1;
                strcpy(ali->alias_words[ali->tail][0],args[1]);
                strcpy(ali->alias_words[ali->tail][1],args[2]);
            
            }
        }
    }

    void unalias(ALIAS *ali,char *args[]){
        if(args[1] == NULL) printf("error: needs an argument\n");
        else{
            for(int i = 0;i <= ali->tail;i++){
                if(!strcmp(args[1],ali->alias_words[i][0])) {
                    for(int j = i;j < ali->tail;j++){
                        strcpy(ali->alias_words[j][0],ali->alias_words[j+1][0]);
                        strcpy(ali->alias_words[j][1],ali->alias_words[j+1][1]);
                    }
                    memset(ali->alias_words[ali->tail][0],'\0',sizeof(ali->alias_words[ali->tail][0]));
                    memset(ali->alias_words[ali->tail][1],'\0',sizeof(ali->alias_words[ali->tail][1]));
                    ali->tail = ali->tail - 1;
                    return;
                }
                
            }
            printf("%s: No such alias\n",args[1]);
        }
    }

    int redirect(char **red){
        int fd;
        if((fd = open(*(red + 1),O_RDWR,0)) == -1){
            perror("open");
            exit(-1);
        }
        int back;
        if(!strcmp(*red ,"<")) {
            back = dup(STDIN_FILENO);
            close(0);
        }
        else {
            back = dup(STDOUT_FILENO);
            close(1);
        }
        dup(fd);
        close(fd);

        *red = NULL;
        return back;
    }



/*-- END OF FILE -----------------------------------------------------------*/