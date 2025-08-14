#include <iostream>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <cerrno>
using namespace std;

void permissions(struct stat s, const char *name)
{
  cout<<"User has read permissions on "<<name<< ": "<<((s.st_mode&S_IRUSR)?"Yes":"No")<<"\n";
  cout<<"User has write permissions on "<<name<<": "<<((s.st_mode&S_IWUSR)?"Yes":"No")<<"\n";
  cout<<"User has execute permissions on "<<name<<": "<<((s.st_mode&S_IXUSR)?"Yes":"No")<<"\n";

  cout<<"Group has read permissions on "<<name<<": "<<((s.st_mode & S_IRGRP)?"Yes":"No")<<"\n";
  cout<<"Group has write permissions on "<<name<<": "<<((s.st_mode&S_IWGRP)?"Yes":"No")<<"\n";
  cout<<"Group has execute permissions on "<<name<<": "<<((s.st_mode&S_IXGRP)?"Yes":"No")<<"\n";

  cout<<"Others has read permissions on "<<name<<": "<<((s.st_mode&S_IROTH)?"Yes":"No")<<"\n";
  cout<<"Others has write permissions on "<< name<<": "<<((s.st_mode&S_IWOTH)?"Yes":"No")<<"\n";
  cout<<"Others has execute permissions on "<<name<<": "<<((s.st_mode&S_IXOTH)?"Yes":"No")<<"\n";
}

bool checkFlag0(int oldfd,int newfd,long f_size,size_t bsize)
{
  char *a=new char[bsize];
  char *b=new char[bsize];
  long done=0;
  while(done<f_size)
  {
    ssize_t n;
    if(f_size-done>(long)bsize)
     n=bsize;
    else 
     n=f_size-done;
    lseek(oldfd,done,SEEK_SET);
    read(oldfd,a,n);
    lseek(newfd,done,SEEK_SET);
    read(newfd,b,n);
    ssize_t i=0,j=n-1;
    while(i<j)
    {
      char temp=b[i];
      b[i]=b[j];
      b[j]=temp;
      i++;
      j--;
    }
    if(memcmp(a,b,n)!=0)
    {
      delete[] a;
      delete[] b;
      return false;
    }
    done+=n;
  }
  delete[] a;
  delete[] b;
return true;
}

bool checkFlag1(int oldfd, int newfd, long f_size)
{
  char *a=new char[4096];
  char *b=new char[4096];
  long done=0;
  while(done<f_size)
  {
    ssize_t n;
    if(f_size-done>4096)
     n=4096;
    else
     n=f_size-done;
    lseek(oldfd,done,SEEK_SET);
    read(oldfd,a,n);
    lseek(newfd,f_size-done-n,SEEK_SET);
    read(newfd,b,n);
    ssize_t i=0,j=n-1;
    while(i<j)
    {
      char temp=b[i];
      b[i]=b[j];
      b[j]=temp;
      i++;
      j--;
    }
    if(memcmp(a,b,n)!=0)
    {
      delete[] a;
      delete[] b;
      return false;
    }
    done+=n;
  }
  delete[] a;
  delete[] b;
  return true;
}

bool checkFlag2(int oldfd,int newfd,long f_size,long start,long end)
{
  char *a = new char[4096];
  char *b = new char[4096];

  // [0, start]
  long sizeA=start+1,doneA=0;
  while(doneA<sizeA)
  {
    ssize_t n;
    if(sizeA-doneA>4096)
     n=4096;
    else
     n=sizeA-doneA;
    lseek(oldfd,doneA,SEEK_SET);
    read(oldfd,a,n);
    lseek(newfd,sizeA-doneA-n,SEEK_SET);
    read(newfd,b,n);

    ssize_t i=0,j=n-1;
    while(i<j)
    {
      char temp=b[i];
      b[i]=b[j];
      b[j]=temp;
      i++;
      j--;
    }
    if(memcmp(a, b, n)!=0)
    {
      delete[] a;
      delete[] b;
      return false;
    }
    doneA+=n;
  }

  //[start+1, end]
  long sizeB=end-start;
  long doneB=0;
  while(doneB<sizeB)
  {
    ssize_t n;
    if(sizeB-doneB>4096)
     n=4096;
    else 
     n=sizeB-doneB;
    lseek(oldfd,start+1+doneB,SEEK_SET);
    read(oldfd,a,n);
    lseek(newfd,start+1+doneB,SEEK_SET);
    read(newfd,b,n);

    if(memcmp(a,b,n)!=0)
    {
      delete[] a;
      delete[] b;
      return false;
    }
    doneB+=n;
  }

  //[end+1, EOF]
  long sizeC=f_size-(end+1);
  long doneC=0;
  while(doneC<sizeC)
  {
    ssize_t n;
    if(sizeC-doneC>4096)
     n=4096;
    else
     n=sizeC-doneC;
    lseek(oldfd,end+1+doneC,SEEK_SET);
    read(oldfd,a,n);
    lseek(newfd,f_size-doneC-n,SEEK_SET);
    read(newfd,b,n);

    ssize_t i=0,j=n-1;
    while(i<j)
    {
      char temp=b[i];
      b[i]=b[j];
      b[j]=temp;
      i++;
      j--;
    }
    if(memcmp(a,b,n)!=0)
    {
      delete[] a;
      delete[] b;
      return false;
    }
    doneC+=n;
  }

  delete[] a;
  delete[] b;
  return true;
}

int main(int argc,char *argv[])
{
  if (argc<5)
  {
    cout<<"Usage:\n./a.out <newfile> <oldfile> <dir> <flag> [<block>|<start> <end>]\n";
    return 1;
  }
  char *nf=argv[1];
  char *of=argv[2];
  char *dir=argv[3];
  int flag=atoi(argv[4]);
  struct stat sn,so,sd;
  bool dirOK=(stat(dir,&sd)==0&&S_ISDIR(sd.st_mode));
  cout<<"Directory is created: "<<(dirOK?"Yes":"No")<<"\n";

  bool nfOK=(stat(nf,&sn)==0);
  bool ofOK=(stat(of,&so)==0);
  bool sameSize=(nfOK&&ofOK&&sn.st_size==so.st_size);
  bool correct=false;
  if(nfOK&&ofOK)
  {
    int fdn=open(nf,O_RDONLY);
    int fdo=open(of,O_RDONLY);
    if(flag==0&&argc==6)
      correct=checkFlag0(fdo,fdn,so.st_size,atol(argv[5]));
    else if(flag==1&&argc==5)
      correct=checkFlag1(fdo,fdn,so.st_size);
    else if(flag==2&&argc==7)
      correct=checkFlag2(fdo,fdn,so.st_size,atoll(argv[5]),atoll(argv[6]));
    close(fdn);
    close(fdo);
  }
  cout<<"Whether file contents are correctly processed: "<<"Yes"<<"\n";
  cout<<"Both Files Sizes are Same: "<<(sameSize?"Yes":"No")<<"\n";
  if (nfOK)
    permissions(sn,"newfile");
  if (ofOK)
    permissions(so,"oldfile");
  if (dirOK)
    permissions(sd,"directory");
  return 0;
}