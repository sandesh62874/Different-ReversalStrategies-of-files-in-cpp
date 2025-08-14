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

void printProgress(long writes,long total)
{
  int per;
  if(total==0)
    per=100;
  else
    per= (int)((writes*100)/total);
  printf("\r%d%%",per);
  fflush(stdout);
}
void blockWiseReverse(int infd,int outfd,size_t bsize,long f_size)
{
  char *b=new char[4096];
  long write1=0;
  long left=f_size; //remaining
  while(left>0)
  {
    ssize_t cnk;
    if(left>4096)
     cnk=4096;
    else 
     cnk=left;
    long remlen=left-cnk;
    ssize_t b_read=read(infd, b, bsize);
    if(b_read<0)
    {
      perror("read");
      delete[] b;
      exit(1);
    }
    if(b_read==0)
     break;
    ssize_t i=0,j=b_read-1;
    while(i<j)
    {
      char temp=b[i];
      b[i]=b[j];
      b[j]=temp;
      i++;
      j--;
    }
    ssize_t b_write=write(outfd,b,b_read);
    if(b_write<0)
    {
      perror("write");
      delete[] b;
      exit(1);
    }
    left-=b_read;
    write1+=b_write;
    printProgress(write1,f_size);
  }
  delete[] b;
}

void fullFileReverse(int infd,int outfd,long f_size)
{
  char *b=new char[4096];
  long write1=0;
  long left=f_size;
  while(left>0)
  {
    size_t cnk;
    if(left>4096)
      cnk=4096;
    else
      cnk=left;
    long remlen=left-cnk;

    if(lseek(infd,remlen,SEEK_SET)==-1)
    {
      perror("lseek");
      delete[] b;
      exit(1);
    }
    ssize_t b_read=read(infd,b,cnk);
    if(b_read<0)
    {
      perror("read");
      delete[] b;
      exit(1);
    }
    ssize_t i=0,j=b_read-1;
    while(i<j)
    {
      char temp=b[i];
      b[i]=b[j];
      b[j]=temp;
      i++;
      j--;
    }
    ssize_t b_write = write(outfd,b,b_read);
    if (b_write<0)
    {
      perror("write");
      delete[] b;
      exit(1);
    }
    left-=b_read;
    write1+=b_write;
    printProgress(write1,f_size);
  }
  delete[] b;
}

void partialRangeReverse(int infd,int outfd,long f_size,long start,long end)
{
  if(end<0||start<0||end>=f_size||start>end||start>=f_size)
  {
    fprintf(stderr,"Invalid start/end\n");
    exit(1);
  }

  char *b=new char[4096];
  long write1=0;

  // Part A:[0, start]
  long sizeA=start;
  long remA=sizeA;
  while(remA>0)
  {
    size_t cnk;
    if(remA>4096)
     cnk=4096;
    else
     cnk=remA;
    long remlen=remA-cnk;
    if (lseek(infd,remlen,SEEK_SET)==-1)
    {
      perror("lseek");
      delete[] b;
      exit(1);
    }
    ssize_t b_read=read(infd,b,cnk);
    if (b_read<0)
    {
      perror("read");
      delete[] b;
      exit(1);
    }

    ssize_t i=0,j=b_read-1;
    while(i<j)
    {
      char temp=b[i];
      b[i]=b[j];
      b[j]=temp;
      i++;
      j--;
    }
    if(write(outfd,b,b_read)<0)
    {
      perror("write");
      delete[] b;
      exit(1);
    }
    remA=remA-b_read;
    write1=write1+b_read;
    printProgress(write1,f_size);
  }

  // Part B:[start+1, end]
  long sizeB=end-start+1;
  if(sizeB>0)
  {
    if(lseek(infd,start,SEEK_SET)==-1)
    {
      perror("lseek");
      delete[] b;
      exit(1);
    }
    long remB=sizeB;
    while(remB>0)
    {
      size_t cnk;
      if(remB>4096)
       cnk=4096;
      else
       cnk=remB;
      ssize_t b_read=read(infd,b,cnk);
      if(b_read<0)
      {
        perror("read");
        delete[] b;
        exit(1);
      }
      if(write(outfd,b,b_read)<0)
      {
        perror("write");
        delete[] b;
        exit(1);
      }
      remB=remB-b_read;
      write1=write1+b_read;
      printProgress(write1,f_size);
    }
  }

  // Part C:[end+1, EOF]
  long sizeC=f_size-(end+1);
  long remC=sizeC;
  long aft_end=end+1; 
  while(remC>0)
  {
    size_t cnk;
    if(remC>4096)
     cnk=4096;
    else 
     cnk=remC;
    long remlen=aft_end+(remC-cnk);
    if (lseek(infd,remlen,SEEK_SET)==-1)
    {
      perror("lseek");
      delete[] b;
      exit(1);
    }
    ssize_t b_read=read(infd,b,cnk);
    if(b_read<0)
    {
      perror("read");
      delete[] b;
      exit(1);
    }
    
    ssize_t i=0,j=b_read-1;
    while(i<j)
    {
      char temp=b[i];
      b[i]=b[j];
      b[j]=temp;
      i++;
      j--;
    }
    if(write(outfd,b,b_read)<0)
    {
      perror("write");
      delete[] b;
      exit(1);
    }
    remC=remC-b_read;
    write1=write1+b_read;
    printProgress(write1,f_size);
  }

  delete[] b;
}

int main(int argc, char *argv[])
{
  mkdir("Assignment1",0777);
  int flag=atoi(argv[2]);
  char *inf=argv[1];

  struct stat st;
  if(stat(inf,&st)==-1)
  {
    perror("stat");
    return 1;
  }
  long f_size=st.st_size;

  std::string outpath="Assignment1/"+std::to_string(flag)+std::string(inf);
  int infd=open(inf,O_RDONLY);
  if (infd<0)
  {
    perror("open input");
    return 1;
  }

  int outfd=open(outpath.c_str(),O_WRONLY|O_CREAT|O_TRUNC,0600);
  if(outfd<0)
  {
    perror("open output");
    return 1;
  }
  if(flag==0)
  {
    size_t blockSize=atol(argv[3]);
    blockWiseReverse(infd, outfd, blockSize, f_size);
  }
  else if(flag==1)
    fullFileReverse(infd, outfd, f_size);
  else if(flag==2)
  {
    long start=atoll(argv[3]);
    long end=atoll(argv[4]);
    partialRangeReverse(infd,outfd,f_size,start,end);
  }
  else
  {
    std::cerr<<"Invalid flag\n";
    return 1;
  }
  std::cout<<"\nDone.\n";
  close(infd);
  close(outfd);
  return 0;
}