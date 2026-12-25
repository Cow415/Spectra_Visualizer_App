#pragma once
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <sstream>
#include <string>
#include <vector>
#include <map>

using Row = std::vector<double>;
using Table = std::vector<Row>;

inline Table parse(const std::string& text, int skip=0) {
    // Select the delimiter and row width with the most usable samples.
    Table best;
    for(char sep : {'\t',';',',',' '}) {
        std::istringstream stream(text);
        std::string line;
        std::map<size_t,Table> groups;
        int index=0;
        while(std::getline(stream,line)){
            if(index++<skip) continue;
            auto first=line.find_first_not_of(" \t\r");
            if(first==std::string::npos || line[first]=='#') continue;
            Row row;
            std::istringstream fields(line);
            std::string token;
            while(sep==' ' ? bool(fields>>token) : bool(std::getline(fields,token,sep))){
                auto begin=token.find_first_not_of(" \t\r\"");
                if(begin==std::string::npos){row.push_back(NAN);continue;}
                token=token.substr(begin,token.find_last_not_of(" \t\r\"")-begin+1);
                if(sep!=',') std::replace(token.begin(),token.end(),',','.');
                char *end=nullptr;
                double v=std::strtod(token.c_str(),&end);
                row.push_back(*end || !std::isfinite(v) ? NAN : v);
            }
            if(sep!=' ' && line.back()==sep) row.push_back(NAN);
            auto count=std::count_if(row.begin(),row.end(),[](double v){return std::isfinite(v);});
            if(count>=2 || (row.size()==1 && count==1)) groups[row.size()].push_back(std::move(row));
        }
        for(auto& [width,rows]:groups)
            if(rows.size()>best.size() || (rows.size()==best.size() && !best.empty() && best.front().size()==1 && width>1))
                best=std::move(rows);
    }
    return best;
}
