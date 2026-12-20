#include<iostream>
#include<fstream>
#include<vector>
#include<string>
#include<set>
#include<map>
#include<algorithm>
using namespace std;

class Analysis {
public:
    virtual void analyze(const vector<string>& lines) = 0;
    virtual void report()=0;
    virtual int getScore(){return 0;}
    virtual vector<string> getSuggestions() {return {};}
    virtual ~Analysis() {}
};

class LineAnalyzer:public Analysis
{
    int total=0,blank=0,comments=0;

public:
    void analyze(const vector<string>& lines) override {
        total=lines.size();
        blank=comments=0;

        for (string line:lines)
        {
            if(line.find_first_not_of(" \t") == string::npos)
                blank++;

            if(line.find("//")!=string::npos ||
                line.find("/*")!=string::npos)
                comments++;
        }
    }

    void report() override
    {
        cout << "\n[Line Analysis]\n";
        cout << "Total Lines   : " << total << endl;
        cout << "Blank Lines   : " << blank << endl;
        cout << "Comment Lines : " << comments << endl;
    }

    int getScore() override
    {
        if (total == 0) return 0;
        int ratio = (comments * 100) / total;
        return (ratio >= 10) ? 10 : 5;
    }

    vector<string> getSuggestions() override
    {
        vector<string> s;
        if (comments < total * 0.1)
            s.push_back("Add more comments");
        return s;
    }
};

class LoopAnalyzer:public Analysis
{
    int loops=0,depth=0;

public:
    void analyze(const vector<string>& lines) override {
        loops=depth=0;
        int current=0;

        for (string line:lines) {
            if (line.find("for") != string::npos ||
                line.find("while") != string::npos) {
                loops++;
                current++;
                depth=max(depth, current);
            }
            if (line.find("}")!=string::npos && current>0)
                current--;
        }   // FIXED
    }       // FIXED

    void report() override
    {
        cout<<"\n[Loop Analysis]\n";
        cout<<"Total Loops   : "<<loops<<endl;
        cout<<"Max Depth     : "<<depth<<endl;

        if(depth>=2)
            cout<<"High Complexity Detected\n";
    }

    int getScore() override {
        return (depth>=2)?5:10;
    }

    vector<string> getSuggestions() override
    {
        vector<string> s;
        if (depth >= 2)
            s.push_back("Reduce nested loops");
        return s;
    }
};

class VariableAnalyzer:public Analysis {
    set<string> vars;
    map<string,int> usage;

public:
    void analyze(const vector<string>& lines) override
    {
        vars.clear();
        usage.clear();

        for (string line:lines) {
            if (line.find("int ")!=string::npos ||
                line.find("float ")!=string::npos ||
                line.find("double ")!=string::npos) {

                size_t pos=line.find(" ");
                string var=line.substr(pos + 1);

                if(var.back() == ';') var.pop_back();

                vars.insert(var);
                usage[var]=0;
            }
        }

        for (string line:lines) {
            for (auto v:vars)
                if (line.find(v)!=string::npos)
                    usage[v]++;
        }
    }

    void report() override {
        cout<<"\n[Variable Analysis]\n";
        for (auto v:vars) {
            cout<<v<<" used " <<usage[v]<<" times\n";
            if (usage[v]<=1)
                cout<<"Unused: "<<v<<endl;
        }
    }

    int getScore() override {
        int penalty=0;
        for (auto v:vars)
            if (usage[v]<=1) penalty+=2;
        return max(0,10-penalty);
    }

    vector<string> getSuggestions() override {
        vector<string> s;
        for (auto v:vars)
            if (usage[v]<=1)
                s.push_back("Remove unused variable: "+v);
        return s;
    }
};

class FunctionAnalyzer:public Analysis {
    int functions=0;

public:
    void analyze(const vector<string>&lines) override
    {
        functions=0;

        for (string line:lines)
        {
            if (line.find("(")!=string::npos &&
                line.find(")")!=string::npos &&
                line.find("{")!=string::npos)
            {

                if (line.find("if")==string::npos &&
                    line.find("for")==string::npos &&
                    line.find("while")==string::npos)
                    functions++;
            }
        }
    }

    void report()override
    {
        cout<<"\n[Function Analysis]\n";
        cout<<"Total Functions: "<<functions<<endl;
    }

    int getScore() override
    {
        return (functions>0)?10:5;
    }
};


class CodeAnalyzer {
    vector<Analysis*> modules;

public:
    void addModule(Analysis* m) {
        modules.push_back(m);
    }

    void run(const vector<string>& lines) {
        int totalScore = 0;
        vector<string> suggestions;

        cout << "\n-------------ANALYSIS REPORT---------\n";

        for (auto m : modules) {
            m->analyze(lines);
            m->report();
            totalScore+=m->getScore();

            vector<string>s=m->getSuggestions();
            suggestions.insert(suggestions.end(), s.begin(), s.end());
        }

        cout<<"\nFinal Score: "<<totalScore<<"/40\n";

        cout<<"\nSuggestions:\n";
        for(auto s:suggestions)
            cout<<"- "<<s<<endl;
    }

    ~CodeAnalyzer() {
        for (auto m:modules)
            delete m;
    }
};

vector<string> readFile(string filename) {
    ifstream file(filename);
    vector<string> lines;
    string line;

    if (!file)
    {
        cout<<"Error opening file\n";
        return lines;
    }

    while (getline(file, line))
        lines.push_back(line);

    return lines;
}

int main()
{
    string filename;
    cout<<"Enter file name: ";
    cin>>filename;

    vector<string> lines=readFile(filename);

    if(lines.empty())
    {
        cout<<"File empty or not found\n";
        return 1;
    }

    CodeAnalyzer analyzer;

    analyzer.addModule(new LineAnalyzer());
    analyzer.addModule(new LoopAnalyzer());
    analyzer.addModule(new VariableAnalyzer());
    analyzer.addModule(new FunctionAnalyzer());

    analyzer.run(lines);

    return 0;
}