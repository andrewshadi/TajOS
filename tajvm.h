/* TJB1: external, bounded interpreted programs. No native execution or syscalls.
 * A program has a 4-byte magic followed by 5-byte instructions (opcode, LE u32).
 * Stack arithmetic wraps modulo 2^32; comparisons are unsigned. */
static int tajvm(const u8*code,u32 size,void(*emit)(u32)){
 if(size<9||size>4000||(size-4)%5||code[0]!='T'||code[1]!='J'||code[2]!='B'||code[3]!='1')return 0;
 u32 stack[64],sp=0,pc=0,count=(size-4)/5,budget=10000,prints=0;
 while(budget--&&pc<count){const u8*p=code+4+pc++*5;u32 x=fat32le(p+1),a,b;
 switch(*p){case 0:return 1; /* HALT */
 case 1:if(sp==64)return 0;stack[sp++]=x;break; /* PUSH */
 case 2:case 3:case 4:case 5:case 6:case 7: /* ADD, SUB, MUL, DIV, EQ, LT */
  if(sp<2)return 0;
  b=stack[--sp];a=stack[sp-1];if(*p==5&&!b)return 0;
  stack[sp-1]=*p==2?a+b:*p==3?a-b:*p==4?a*b:*p==5?a/b:*p==6?a==b:a<b;break;
 case 8:if(!sp||++prints>64)return 0;emit(stack[--sp]);break; /* PRINT */
 case 9:if(x>=count)return 0;pc=x;break; /* JMP */
 case 10:if(!sp||x>=count)return 0;if(!stack[--sp])pc=x;break; /* JZ */
 case 11:if(!sp||sp==64)return 0;stack[sp]=stack[sp-1];sp++;break; /* DUP */
 case 12:if(!sp)return 0;sp--;break; /* DROP */
 default:return 0;}}
 return 0;
}
static void vm_emit(u32 n){char s[12];digits(s,n);puts(s);putc('\n');}
static void fat_run(const char*name){static u8 code[4000];struct fat_entry e;if(!fat_lookup(&fatvol,name,&e)||!fat_readfile(&fatvol,&e,code,sizeof code)){puts("Cannot load TJB program from FAT32.\n");return;}puts(tajvm(code,e.size,vm_emit)?"Program exited normally.\n":"Program rejected / execution limit.\n");}
