#include <stdio.h>
void reverse_str(char *p);
int main()
{
    char str[80];
    fgets(str, sizeof(str), stdin);//输入字符串（等价于题面 gets，避免安全隐患）
    reverse_str(str);
    return 0;
}
void reverse_str(char *p)
{
    if(*p)
    {
        reverse_str(p+1);
        putchar(*p);
    }
}
