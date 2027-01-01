#include "Solver/BoundedSearch.h"
#include "Model/RubiksCube1dArray.cpp"
#include "Model/RubiksCube3dArray.cpp"
#include <sys/resource.h>

const vector<string> methods={"BFS","DFS","IDDFS","IDA*","parallel"};
void require(bool ok){if(!ok) throw runtime_error("search invariant failed");}
template<class T> void inverses(){
    T c;
    for(int i=0;i<18;i++){
        c.move(Move(i));
        require(!c.isSolved());
        c.invert(Move(i));
        require(c.isSolved());
    }
}
void check(Cube c, const Result& r){
    require(r.path.has_value());
    for(auto m:*r.path)c.move(m);
    require(c.isSolved());
}

int main(int argc,char** argv){
    if(argc==2 && string(argv[1])=="--test"){
        inverses<Cube>();
        inverses<RubiksCube1dArray>();
        inverses<RubiksCube3dArray>();
        require(distances.size()==262);
        for(int i=0;i<18;++i){
            Cube c;
            for(int j:{i,(i+4)%18,(i+9)%18}) c.move(Move(j));
            auto baseline=bfs(c,3);
            check(c,baseline);
            for(auto m:methods) {
                auto r=solve(c,m,3);
                check(c,r);
                if(m!="DFS")require(r.path->size()==baseline.path->size());
            }
            require(!solve(c,"IDA*",0).path);
        }
        for(auto m:methods)require(solve(Cube(),m,0).path->empty());
        return 0;
    }
    if(argc==4 && string(argv[1])=="--bench"){
        string method=argv[2], digit=argv[3];
        if(find(methods.begin(),methods.end(),method)==methods.end() ||
           digit.size()!=1 || digit[0]<'1'||digit[0]>'4')return 2;
        int d=digit[0]-'0';
        Cube c;
        int sequence[]={3,6,12,1};
        for(int i=0;i<d;i++)c.move(Move(sequence[i]));
        auto start=chrono::steady_clock::now();
        auto r=solve(c,method,d);
        auto us=chrono::duration_cast<chrono::microseconds>(chrono::steady_clock::now()-start);
        check(c,r);
        rusage usage{};
        getrusage(RUSAGE_SELF,&usage);
        cout<<method<<","<<d<<","<<r.path->size()<<","<<r.expanded<<","<<r.pruned
            <<","<<r.peak<<","<<us.count()<<","<<usage.ru_maxrss<<"\n";
        return 0;
    }
    Cube c;
    for(int i=1;i<argc;i++){
        int j=0;
        while(j<18 && RubiksCube::getMove(Move(j))!=argv[i])++j;
        if(j==18){cerr<<"Unknown move: "<<argv[i]<<"\n";return 2;}
        c.move(Move(j));
    }
    auto r=solve(c,"parallel",7);
    if(!r.path){cerr<<"No solution within seven moves\n";return 1;}
    check(c,r);
    for(auto m:*r.path)cout<<RubiksCube::getMove(m)<<" ";
    cout<<"\n";
}
