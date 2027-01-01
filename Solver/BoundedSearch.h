#pragma once
#include "../Model/RubiksCubeBitboard.cpp"
using Cube = RubiksCubeBitboard;
using Move = RubiksCube::MOVE;
using Path = vector<Move>;
using Key = array<uint64_t,6>;

struct KeyHash {
    size_t operator()(const Key& k) const {
        size_t h = 0;
        for (auto face:k) h ^= face + 0x9e3779b9 + (h<<6) + (h>>2);
        return h;
    }
};
Key key(const Cube& cube) {
    Key k;
    copy_n(cube.bitboard,6,k.begin());
    return k;
}

using Table = unordered_map<Key,int,KeyHash>;
// Exact reverse distances through radius two. A miss costs at least three moves.
Table buildDistances() {
    Table table;
    Cube root;
    queue<Cube> pending;
    pending.push(root);
    table.emplace(key(root),0);
    while(!pending.empty()) {
        auto c=pending.front();
        pending.pop();
        int d=table.at(key(c));
        if(d==2) continue;
        for(int i=0;i<18;++i) {
            c.move(Move(i));
            if(table.emplace(key(c),d+1).second) pending.push(c);
            c.invert(Move(i));
        }
    }
    return table;
}
const Table distances=buildDistances();

struct Result {
    optional<Path> path;
    size_t expanded=0, peak=0, pruned=0;
};

Result bfs(Cube start,int limit) {
    Result result;
    queue<pair<Cube,Path>> q;
    q.push({start,{}});
    Table seen{{key(start),0}};
    while(!q.empty()){
        auto [cube,path]=q.front();
        q.pop();
        if(cube.isSolved()){result.path=path;break;}
        if(int(path.size())>=limit) continue;
        ++result.expanded;
        for(int i=0;i<18;i++) {
            if(!path.empty() && int(path.back())/3==i/3) continue;
            cube.move(Move(i));
            if(seen.emplace(key(cube),1).second) {
                auto next=path;
                next.push_back(Move(i));
                q.push({cube,next});
            } else ++result.pruned;
            cube.invert(Move(i));
        }
    }
    result.peak=seen.size();
    return result;
}

struct Search {
    Result result;
    // A last-face restriction changes successor sets. Keep independent tables.
    array<Table,7> seen;
    size_t entries=0;
    bool visit(Cube& c, int remaining, Path& path, bool heuristic) {
        if(c.isSolved()){result.path=path;return true;}
        if(remaining==0) return false;
        Key k=key(c);
        if(heuristic) {
            auto it=distances.find(k);
            if((it==distances.end()?3:it->second)>remaining) {
                ++result.pruned;
                return false;
            }
        }
        int last=path.empty()?6:int(path.back())/3;
        auto [it,fresh]=seen[last].emplace(k,remaining);
        if(!fresh && it->second>=remaining){++result.pruned;return false;}
        it->second=remaining;
        entries+=fresh;
        result.peak=max(result.peak,entries);
        ++result.expanded;
        for(int i=0;i<18;i++){
            if(i/3==last) continue;
            c.move(Move(i));
            path.push_back(Move(i));
            bool found=visit(c,remaining-1,path,heuristic);
            path.pop_back();
            c.invert(Move(i));
            if(found) return true;
        }
        return false;
    }
};

Result solve(Cube cube,string method,int limit) {
    if(method=="BFS") return bfs(cube,limit);
    Result answer;
    for(int d=method=="DFS"?limit:0;d<=limit;d++){
        if(method=="parallel" && d>0) {
            // Root partitions are disjoint work units. Collect in fixed order.
            vector<future<Result>> tasks;
            for(int worker=0;worker<4;worker++){
                tasks.push_back(async(launch::async,[cube,d,worker]() mutable {
                    Search s;
                    for(int i=worker;i<18;i+=4){
                        Path p{Move(i)};
                        cube.move(Move(i));
                        bool ok=s.visit(cube,d-1,p,true);
                        cube.invert(Move(i));
                        if(ok) break;
                    }
                    return s.result;
                }));
            }
            size_t total=0;
            for(auto& task:tasks) {
                auto r=task.get();
                answer.expanded+=r.expanded;
                answer.pruned+=r.pruned;
                total+=r.peak;
                if(!answer.path && r.path) answer.path=r.path;
            }
            answer.peak=max(answer.peak,total);
        } else {
            Search s;
            Path path;
            s.visit(cube,d,path,method=="IDA*");
            answer.expanded+=s.result.expanded;
            answer.pruned+=s.result.pruned;
            answer.peak=max(answer.peak,s.result.peak);
            answer.path=s.result.path;
        }
        if(answer.path) break;
    }
    return answer;
}
