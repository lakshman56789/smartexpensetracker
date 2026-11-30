#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <algorithm>
#include <iomanip>
#include <cstdlib>
using namespace std;
struct Transaction { string id,type,amount,category,description,date,method; };
string clean(string s){for(char &c:s)if(c=='|'||c=='\n'||c=='\r')c=' ';return s;}
vector<string> split(string s){vector<string> v; string x; stringstream ss(s); while(getline(ss,x,'|'))v.push_back(x);return v;}
vector<Transaction> load(){vector<Transaction> v;ifstream f("data/transactions.csv");string l;while(getline(f,l)){auto p=split(l);if(p.size()>=7)v.push_back({p[0],p[1],p[2],p[3],p[4],p[5],p[6]});}return v;}
void save(const vector<Transaction>&v){ofstream f("data/transactions.csv");for(auto&t:v)f<<t.id<<'|'<<t.type<<'|'<<t.amount<<'|'<<t.category<<'|'<<clean(t.description)<<'|'<<t.date<<'|'<<t.method<<'\n';}
string setting(string key,string def="0"){ifstream f("data/settings.txt");string l;while(getline(f,l)){auto p=split(l);if(p.size()>1&&p[0]==key)return p[1];}return def;}
void setSetting(string key,string val){vector<pair<string,string>>v;ifstream f("data/settings.txt");string l;bool found=false;while(getline(f,l)){auto p=split(l);if(p.size()>1){if(p[0]==key){p[1]=val;found=true;}v.push_back({p[0],p[1]});}}if(!found)v.push_back({key,val});ofstream o("data/settings.txt");for(auto&p:v)o<<p.first<<'|'<<p.second<<'\n';}
vector<string> categories(string type){
 vector<string> v=type=="Expense"?vector<string>{"Food","Travel","Shopping","Education","Bills","Health","Entertainment","Rent","Others"}:vector<string>{"Salary","Freelancing","Scholarship","Business","Gift","Others"};
 vector<string> hidden; ifstream f("data/categories.txt"); string l;
 while(getline(f,l)){auto p=split(l);if(p.size()>1&&p[0]=="-"+type)hidden.push_back(p[1]);else if(p.size()>1&&p[0]==type&&find(v.begin(),v.end(),p[1])==v.end())v.push_back(p[1]);}
 v.erase(remove_if(v.begin(),v.end(),[&](const string& name){return find(hidden.begin(),hidden.end(),name)!=hidden.end();}),v.end());return v;
}
string esc(string s){string o;for(char c:s){if(c=='"'||c=='\\')o+='\\';if(c=='\n')o+="\\n";else o+=c;}return o;}
string arr(vector<string>v){string o="[";for(size_t i=0;i<v.size();i++){if(i)o+=',';o+='"'+esc(v[i])+'"';}return o+"]";}
int main(int argc,char**argv){string cmd=argc>1?argv[1]:"get",line;getline(cin,line);auto a=split(line);auto v=load();
 if(cmd=="add"){if(a.size()<6)return cout<<"ERROR",0;int id=1;for(auto&t:v)id=max(id,atoi(t.id.c_str())+1);v.push_back({to_string(id),a[0],a[1],a[2],clean(a[3]),a[4],a[5]});save(v);cout<<"OK";}
 else if(cmd=="update"){if(a.size()<7)return cout<<"ERROR",0;for(auto&t:v)if(t.id==a[0]){t.type=a[1];t.amount=a[2];t.category=a[3];t.description=clean(a[4]);t.date=a[5];t.method=a[6];}save(v);cout<<"OK";}
 else if(cmd=="delete"){v.erase(remove_if(v.begin(),v.end(),[&](auto&t){return !a.empty()&&t.id==a[0];}),v.end());save(v);cout<<"OK";}
 else if(cmd=="income"){if(a.size()>1){setSetting("monthlyIncome",a[0]);setSetting("creditDay",a[1]);}cout<<"OK";}
 else if(cmd=="budget"){if(a.size()>1){setSetting("overallBudget",a[0]);if(a[1]!="-")setSetting("categoryBudget_"+a[1],a.size()>2?a[2]:"0");}cout<<"OK";}
 else if(cmd=="category"){if(a.size()>1){vector<pair<string,string>> c;ifstream in("data/categories.txt");string l;while(getline(in,l)){auto p=split(l);if(p.size()>1&&!(p[0]=="-"+a[0]&&p[1]==a[1]))c.push_back({p[0],p[1]});}bool exists=false;for(auto &p:c)if(p.first==a[0]&&p.second==a[1])exists=true;if(!exists)c.push_back({a[0],clean(a[1])});ofstream f("data/categories.txt");for(auto &p:c)f<<p.first<<'|'<<p.second<<'\n';}cout<<"OK";}
 else if(cmd=="delcategory"){if(a.size()>1){vector<pair<string,string>>c;ifstream f("data/categories.txt");string l;while(getline(f,l)){auto p=split(l);if(p.size()>1&&!(p[0]==a[0]&&p[1]==a[1]))c.push_back({p[0],p[1]});}vector<string> defaults=a[0]=="Expense"?vector<string>{"Food","Travel","Shopping","Education","Bills","Health","Entertainment","Rent","Others"}:vector<string>{"Salary","Freelancing","Scholarship","Business","Gift","Others"};if(find(defaults.begin(),defaults.end(),a[1])!=defaults.end())c.push_back({"-"+a[0],a[1]});ofstream o("data/categories.txt");for(auto&p:c)o<<p.first<<'|'<<p.second<<'\n';}cout<<"OK";}
 else if(cmd=="recurring"){if(a.size()>3){ofstream f("data/recurring.csv",ios::app);int id=1;ifstream in("data/recurring.csv");string l;while(getline(in,l))id++;f<<id<<'|'<<a[0]<<'|'<<a[1]<<'|'<<clean(a[2])<<'|'<<a[3]<<"|1\n";}cout<<"OK";}
 else if(cmd=="toggle"){if(a.size()>1){vector<string>lines;ifstream f("data/recurring.csv");string l;while(getline(f,l)){auto p=split(l);if(p.size()>5&&p[0]==a[0])p[5]=a[1];string z;for(size_t i=0;i<p.size();i++){if(i)z+='|';z+=p[i];}lines.push_back(z);}ofstream o("data/recurring.csv");for(auto&s:lines)o<<s<<'\n';}cout<<"OK";}
 else if(cmd=="confirm"){if(a.size()>1){ifstream f("data/recurring.csv");string l;while(getline(f,l)){auto p=split(l);if(p.size()>5&&p[0]==a[0]){int id=1;for(auto&t:v)id=max(id,atoi(t.id.c_str())+1);v.push_back({to_string(id),"Expense",p[1],p[2],p[3],a[1],"Recurring"});}}save(v);}cout<<"OK";}
 else if(cmd=="get"){string o="{\"transactions\":[";for(size_t i=0;i<v.size();i++){auto&t=v[i];if(i)o+=',';o+="{\"id\":\""+t.id+"\",\"type\":\""+esc(t.type)+"\",\"amount\":"+t.amount+",\"category\":\""+esc(t.category)+"\",\"description\":\""+esc(t.description)+"\",\"date\":\""+t.date+"\",\"method\":\""+esc(t.method)+"\"}";}o+="],\"monthlyIncome\":"+setting("monthlyIncome")+",\"creditDay\":"+setting("creditDay","1")+",\"overallBudget\":"+setting("overallBudget")+",\"expenseCategories\":"+arr(categories("Expense"))+",\"incomeCategories\":"+arr(categories("Income"))+",\"categoryBudgets\":{";auto c=categories("Expense");for(size_t i=0;i<c.size();i++){if(i)o+=',';o+='"'+esc(c[i])+"\":"+setting("categoryBudget_"+c[i]);}o+="},\"recurring\":[";ifstream f("data/recurring.csv");string l;bool first=true;while(getline(f,l)){auto p=split(l);if(p.size()>5){if(!first)o+=',';first=false;o+="{\"id\":\""+p[0]+"\",\"amount\":"+p[1]+",\"category\":\""+esc(p[2])+"\",\"description\":\""+esc(p[3])+"\",\"day\":"+p[4]+",\"active\":"+(p[5]=="1"?"true":"false")+"}";}}o+="]}";cout<<o;}
 else { cout << "ERROR"; }
 return 0;
}
