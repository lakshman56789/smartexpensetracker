#define main spendwise_cli_main
#include "main.cpp"
#undef main

#include <cstdio>
#include <cerrno>
#include <sys/stat.h>
#ifdef _WIN32
  #include <direct.h>
  #include <io.h>
#else
  #include <unistd.h>
#endif
#include <fstream>
#include <sstream>
#include <ctime>
#include <map>
#ifdef _WIN32
  #define WIN32_LEAN_AND_MEAN
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #pragma comment(lib, "ws2_32.lib")
  using socket_t = SOCKET;
  #define CLOSESOCK closesocket
#else
  #include <sys/types.h>
  #include <sys/socket.h>
  #include <netinet/in.h>
  #include <arpa/inet.h>
  #include <unistd.h>
  using socket_t = int;
  #define INVALID_SOCKET (-1)
  #define SOCKET_ERROR (-1)
  #define CLOSESOCK close
#endif
using namespace std;
// Small C++11-compatible path helpers (replaces std::filesystem so GCC 6.3 works).
namespace fs {
class path {
    std::string value;
public:
    path() {}
    path(const std::string& s) : value(s) {}
    path(const char* s) : value(s) {}
    std::string string() const { return value; }
    operator std::string() const { return value; }
    path parent_path() const { size_t p=value.find_last_of("/\\"); return p==std::string::npos ? path(".") : path(value.substr(0,p)); }
    path operator/(const path& other) const {
        if (value.empty()) return other;
        char last = value[value.size()-1];
        return path(value + ((last=='/' || last=='\\') ? "" : "\\") + other.value);
    }
};
static path absolute(const path& p) {
    // GCC 6.3 MinGW does not consistently expose _fullpath/realpath.
    // The launcher runs from the project directory, so a relative path is sufficient.
    return p;
}
static void current_path(const path& p) {
#ifdef _WIN32
    _chdir(p.string().c_str());
#else
    chdir(p.string().c_str());
#endif
}
static bool exists(const path& p) { struct stat st; return stat(p.string().c_str(), &st)==0; }
static bool is_regular_file(const path& p) { struct stat st; return stat(p.string().c_str(), &st)==0 && (st.st_mode & S_IFMT)==S_IFREG; }
static void create_directories(const path& p) {
#ifdef _WIN32
    _mkdir(p.string().c_str());
#else
    mkdir(p.string().c_str(), 0777);
#endif
}
static bool remove(const path& p, int&) { return std::remove(p.string().c_str())==0; }
}

static string jsonEscape(const string& s) {
    string o;
    for (unsigned char c : s) {
        switch (c) { case '"': o += "\\\""; break; case '\\': o += "\\\\"; break;
        case '\n': o += "\\n"; break; case '\r': o += "\\r"; break; case '\t': o += "\\t"; break;
        default: if (c < 32) o += ' '; else o += (char)c; }
    }
    return o;
}
static string jsonField(const string& body, const string& key, const string& fallback="") {
    string needle = "\"" + key + "\""; size_t p = body.find(needle);
    if (p == string::npos) return fallback;
    p = body.find(':', p + needle.size()); if (p == string::npos) return fallback; ++p;
    while (p < body.size() && isspace((unsigned char)body[p])) ++p;
    if (p >= body.size()) return fallback;
    if (body[p] == '"') {
        ++p; string out; bool esc = false;
        for (; p < body.size(); ++p) { char c=body[p]; if (esc) { if(c=='n')out+='\n'; else if(c=='r')out+='\r'; else if(c=='t')out+='\t'; else out+=c; esc=false; }
            else if(c=='\\') esc=true; else if(c=='"') break; else out+=c; }
        return out;
    }
    size_t e=p; while(e<body.size() && body[e]!=',' && body[e]!='}' && !isspace((unsigned char)body[e])) ++e;
    return body.substr(p,e-p);
}
static string cleanInput(string s) { for(char &c:s) if(c=='|'||c=='\n'||c=='\r') c=' '; return s; }
static string cli(const string& cmd, const string& fields="") {
    static int serial=0; string in="data/.request_"+to_string(++serial)+".txt", out="data/.response_"+to_string(serial)+".txt";
    { ofstream f(in, ios::binary); f << fields << '\n'; }
    string exe = fs::absolute("SpendWise.exe").string();
#ifndef _WIN32
    exe = fs::absolute("./SpendWise").string();
#endif
    string command = "\""+exe+"\" --cli "+cmd+" < \""+in+"\" > \""+out+"\"";
    int rc = system(command.c_str());
    ifstream f(out, ios::binary); string result((istreambuf_iterator<char>(f)),{});
    int ec=0; fs::remove(in,ec); fs::remove(out,ec);
    if(rc != 0) throw runtime_error("C++ data engine failed");
    while(!result.empty() && (result.back()=='\n'||result.back()=='\r')) result.pop_back();
    if(result.rfind("ERROR",0)==0) throw runtime_error("Invalid request");
    return result;
}
static string todayISO() { time_t now=time(nullptr); tm t{};
#ifdef _WIN32
 tm* local = std::localtime(&now);
 if (local) t = *local;
#else
 localtime_r(&now,&t);
#endif
 char b[16]; strftime(b,sizeof(b),"%Y-%m-%d",&t); return b; }
static int daysInMonth(int y,int m) { static int d[]={31,28,31,30,31,30,31,31,30,31,30,31}; bool leap=(y%4==0&&y%100!=0)||y%400==0; return d[m-1]+(m==2&&leap); }
static string makeDate(int y,int m,int d) { char b[16]; snprintf(b,sizeof(b),"%04d-%02d-%02d",y,m,d); return b; }
static string getData() {
    string raw=cli("get");
    string income=cli("get");
    string amount=jsonField(income,"monthlyIncome","0"), dayS=jsonField(income,"creditDay","1");
    double monthly=atof(amount.c_str()); int credit=atoi(dayS.c_str());
    string today=todayISO(); int y=atoi(today.substr(0,4).c_str()), m=atoi(today.substr(5,2).c_str()), d=atoi(today.substr(8,2).c_str());
    if(monthly>0) {
        if(!fs::exists("data/income_start.txt")){ ofstream f("data/income_start.txt"); f<<today.substr(0,7); }
        ifstream sf("data/income_start.txt"); string start; sf>>start;
        int sy=y, sm=m; if(start.size()>=7){sy=atoi(start.substr(0,4).c_str());sm=atoi(start.substr(5,2).c_str());}
        string tx=raw; // prevent duplicate monthly income by checking existing JSON rows
        for(int yy=sy,mm=sm; yy<y || (yy==y&&mm<=m); ) {
            int dueDay=min(max(1,credit),daysInMonth(yy,mm)); string due=makeDate(yy,mm,dueDay); string key=due.substr(0,7);
            string marker="\"category\":\"Monthly Income\""; size_t pos=tx.find(marker); bool exists=false;
            while(pos!=string::npos){size_t dp=tx.find("\"date\":\"",pos); if(dp!=string::npos && tx.substr(dp+8,7)==key){exists=true;break;} pos=tx.find(marker,pos+1);}
            if(due<=today&&!exists){ cli("add", "Income|"+amount+"|Monthly Income|Automatic monthly income|"+due+"|Automatic"); tx=cli("get"); }
            ++mm; if(mm==13){mm=1;++yy;}
        }
    }
    string data=cli("get");
    // Add summary and pending recurring data to the backend JSON response.
    double inc=0, exp=0, balance=0;
    size_t p=data.find("\"transactions\":["); size_t end=data.find("],\"monthlyIncome\"",p);
    if(p!=string::npos&&end!=string::npos){string rows=data.substr(p,end-p); size_t q=0;
        while((q=rows.find("{\"id\":\"",q))!=string::npos){size_t e=rows.find('}',q);if(e==string::npos)break;string row=rows.substr(q,e-q+1);string type=jsonField(row,"type"), am=jsonField(row,"amount","0"), date=jsonField(row,"date");double v=atof(am.c_str()); if(type=="Income")balance+=v;else balance-=v;if(date.size()>=7&&date.substr(0,7)==today.substr(0,7)){if(type=="Income")inc+=v;else exp+=v;}q=e+1;}
    }
    string pending="["; bool first=true;
    ifstream rf("data/recurring.csv"); string line;
    while(getline(rf,line)){auto a=split(line);if(a.size()>5&&a[5]=="1") {int dueDay=atoi(a[4].c_str());string due=makeDate(y,m,min(max(1,dueDay),daysInMonth(y,m))); if(due<=today){
        // Skip if this recurring item has already been recorded this month.
        bool found=false; string tx=cli("get"); size_t z=tx.find("\"transactions\":["); size_t ze=tx.find("],\"monthlyIncome\"",z); string rows=(z!=string::npos&&ze!=string::npos)?tx.substr(z,ze-z):"";
        size_t k=0; while((k=rows.find("\"method\":\"Recurring\"",k))!=string::npos){size_t st=rows.rfind('{',k), en=rows.find('}',k);if(st!=string::npos&&en!=string::npos){string row=rows.substr(st,en-st+1);if(jsonField(row,"category")==a[2]&&jsonField(row,"description")==a[3]&&jsonField(row,"date").substr(0,7)==today.substr(0,7)){found=true;break;}}++k;}
        if(!found){if(!first)pending+=',';first=false;pending+="{\"id\":\""+jsonEscape(a[0])+"\",\"amount\":"+a[1]+",\"category\":\""+jsonEscape(a[2])+"\",\"description\":\""+jsonEscape(a[3])+"\",\"day\":"+a[4]+",\"active\":true,\"dueDate\":\""+due+"\"}";}
    }}}
    pending+="]";
    if(!data.empty()&&data.back()=='}')data.pop_back();
    data+=",\"summary\":{\"income\":"+to_string(inc)+",\"expenses\":"+to_string(exp)+",\"balance\":"+to_string(balance)+"},\"pendingRecurring\":"+pending+"}";
    return data;
}
static string mime(const string& path){auto p=path.rfind('.');string e=p==string::npos?"":path.substr(p);if(e==".html")return"text/html; charset=utf-8";if(e==".css")return"text/css; charset=utf-8";if(e==".js")return"application/javascript; charset=utf-8";if(e==".svg")return"image/svg+xml";if(e==".png")return"image/png";if(e==".jpg"||e==".jpeg")return"image/jpeg";return"application/octet-stream";}
static string api(const string& method,const string& path,const string& body,int& status){
    if(method=="GET"&&path=="/api/data")return getData();
    if(method!="POST"){status=404;return"{\"error\":\"Not found\"}";}
    vector<string> fields; string cmd;
    if(path=="/api/transaction"){cmd="add";fields={"type","amount","category","description","date","method"};}
    else if(path=="/api/transaction/update"){cmd="update";fields={"id","type","amount","category","description","date","method"};}
    else if(path=="/api/transaction/delete"){cmd="delete";fields={"id"};}
    else if(path=="/api/income"){string a=cleanInput(jsonField(body,"amount")),d=cleanInput(jsonField(body,"day"));string out=cli("income",a+"|"+d);ofstream f("data/income_start.txt");f<<todayISO().substr(0,7);return"{\"ok\":true}";}
    else if(path=="/api/budget"){cmd="budget";fields={"overall","category","categoryAmount"};}
    else if(path=="/api/category"){cmd="category";fields={"type","name"};}
    else if(path=="/api/category/delete"){cmd="delcategory";fields={"type","name"};}
    else if(path=="/api/recurring"){cmd="recurring";fields={"amount","category","description","day"};}
    else if(path=="/api/recurring/toggle"){cmd="toggle";fields={"id","active"};}
    else if(path=="/api/recurring/confirm"){cmd="confirm";fields={"id","date"};}
    else {status=404;return"{\"error\":\"Unknown endpoint\"}";}
    string line;for(size_t i=0;i<fields.size();++i){string v=jsonField(body,fields[i]);if(fields[i]=="active"&&v!="true")v="0";else if(fields[i]=="active")v="1";if(path=="/api/budget"&&fields[i]=="category"&&v.empty())v="-";if(i)line+='|';line+=cleanInput(v);}
    cli(cmd,line);return"{\"ok\":true}";
}
static void sendAll(socket_t s,const string& data){size_t sent=0;while(sent<data.size()){int n=send(s,data.data()+sent,(int)(data.size()-sent),0);if(n<=0)break;sent+=n;}}
static void handle(socket_t client){
    string req;char buf[8192];size_t headerEnd=string::npos;size_t contentLength=0;
    while((headerEnd=req.find("\r\n\r\n"))==string::npos){int n=recv(client,buf,sizeof(buf),0);if(n<=0)return;req.append(buf,n);if(req.size()>1024*1024)return;}
    string headers=req.substr(0,headerEnd+2);istringstream hs(headers);string method,path,version;hs>>method>>path>>version;
    string lower=headers;transform(lower.begin(),lower.end(),lower.begin(),[](unsigned char c){return (char)tolower(c);});size_t cl=lower.find("content-length:");if(cl!=string::npos){cl+=15;while(cl<lower.size()&&isspace((unsigned char)lower[cl]))++cl;contentLength=atoi(lower.c_str()+cl);}
    size_t bodyStart=headerEnd+4;while(req.size()-bodyStart<contentLength){int n=recv(client,buf,sizeof(buf),0);if(n<=0)break;req.append(buf,n);}
    string body=bodyStart<req.size()?req.substr(bodyStart,contentLength):"";int status=200;string payload;string type="application/json; charset=utf-8";
    try{
        if(path.rfind("/api/",0)==0)payload=api(method,path,body,status);
        else if(method=="GET") {string rel=path=="/"?"index.html":path.substr(1);if(rel.find("..")!=string::npos)throw runtime_error("Invalid path");fs::path file=fs::path("frontend")/rel;if(!fs::exists(file)||!fs::is_regular_file(file)){status=404;payload="Not found";type="text/plain";}else{ifstream f(file,ios::binary);payload.assign(istreambuf_iterator<char>(f),{});type=mime(file.string());}}
        else {status=404;payload="Not found";type="text/plain";}
    }catch(const exception& e){status=400;payload="{\"error\":\""+jsonEscape(e.what())+"\"}";type="application/json; charset=utf-8";}
    string statusText=status==200?"OK":status==404?"Not Found":status==400?"Bad Request":"Error";
    ostringstream response;response<<"HTTP/1.1 "<<status<<" "<<statusText<<"\r\nContent-Type: "<<type<<"\r\nContent-Length: "<<payload.size()<<"\r\nCache-Control: no-store\r\nConnection: close\r\nAccess-Control-Allow-Origin: *\r\n\r\n";
    sendAll(client,response.str()+payload);CLOSESOCK(client);
}
int main(int argc,char**argv){
    if(argc>=3&&string(argv[1])=="--cli")return spendwise_cli_main(argc-1,argv+1);
    fs::current_path(fs::absolute(fs::path(argv[0])).parent_path());fs::create_directories("data");
    for(const string f:{"transactions.csv","settings.txt","categories.txt","recurring.csv"})if(!fs::exists(fs::path("data")/f)){ofstream o(fs::path("data")/f);}
#ifdef _WIN32
    WSADATA wsa;if(WSAStartup(MAKEWORD(2,2),&wsa)!=0){cerr<<"Winsock startup failed\n";return 1;}
#endif
    socket_t server=socket(AF_INET,SOCK_STREAM,0);if(server==INVALID_SOCKET){cerr<<"Could not create server socket\n";return 1;}
    int yes=1;setsockopt(server,SOL_SOCKET,SO_REUSEADDR,(const char*)&yes,sizeof(yes));sockaddr_in addr{};addr.sin_family=AF_INET;addr.sin_port=htons(8000);addr.sin_addr.s_addr=inet_addr("127.0.0.1");
    if(bind(server,(sockaddr*)&addr,sizeof(addr))==SOCKET_ERROR||listen(server,16)==SOCKET_ERROR){cerr<<"Port 8000 is unavailable. Close another SpendWise window and try again.\n";CLOSESOCK(server);return 1;}
    cout<<"SpendWise is running at http://127.0.0.1:8000\n"<<flush;
#ifdef _WIN32
    // Open the default browser automatically; no Python or batch file is needed.
    system("start \"\" http://127.0.0.1:8000");
#else
    system("xdg-open http://127.0.0.1:8000 >/dev/null 2>&1 &");
#endif
    while(true){socket_t client=accept(server,nullptr,nullptr);if(client==INVALID_SOCKET)continue;handle(client);}
}
