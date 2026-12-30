#include<iostream>
using namespace std;

class Matrix;

class MatrixNode{//陣列節點
    friend class Matrix;
    friend istream& operator>>(istream& is,Matrix& m);
    friend ostream& operator<<(ostream& os,const Matrix& m);

private:
    int row;
    int col;
    int value;//下一節點(串列)
    MatrixNode* rowLink;
    MatrixNode* colLink;
public:
    MatrixNode(int r,int c,int v){//節點建構子
        row=r;
        col=c;
        value=v;
        rowLink=nullptr;
        colLink=nullptr;
    }
};

class Matrix{//陣列串列
    friend istream& operator>>(istream& is,Matrix& m);
    friend ostream& operator<<(ostream& os,const Matrix& m);
private:
    int rows;
    int cols;
    int terms;
    MatrixNode** rowHeaders;//指標陣列，儲存每列串列起點
    MatrixNode** colHeaders;
    int headerCount;//表頭陣列的容量(取最大值)
public:
    void initHeaders(){//建立空行、列表頭陣列
        if(rows>=cols){
            headerCount=rows;
        }else{
            headerCount=cols;
        }

        if(rows>0){
            rowHeaders=new MatrixNode*[rows];
            for(int i=0;i<rows;i++){
                rowHeaders[i]=new MatrixNode(i,-1,0);
                rowHeaders[i]->rowLink=rowHeaders[i];//空列指回自己 環狀串列起點及終點
                rowHeaders[i]->colLink=rowHeaders[i];
            }
        }else{
            rowHeaders=nullptr;
        }

        if(cols>0){
            colHeaders=new MatrixNode*[cols];
            for(int j=0;j<cols;j++){
                colHeaders[j]=new MatrixNode(-1,j,0);
                colHeaders[j]->rowLink=colHeaders[j];
                colHeaders[j]->colLink=colHeaders[j];
            }
        }else{
            colHeaders=nullptr;
        }
    }

    Matrix(int r,int c){
        rows=r;
        cols=c;
        terms=0;
        headerCount=0;
        rowHeaders=nullptr;
        colHeaders=nullptr;
        initHeaders();
    }

    ~Matrix(){//解構子
        if(rowHeaders!=nullptr){//沿每列把節點刪除
            for(int i=0;i<rows;i++){
                MatrixNode* headNode=rowHeaders[i];
                MatrixNode* cur=headNode->rowLink;
                while(cur!=headNode){//回到表頭停止
                    MatrixNode* next=cur->rowLink;
                    delete cur;
                    cur=next;
                }
                delete headNode;
            }
            delete[] rowHeaders;
            rowHeaders=nullptr;
        }

        if(colHeaders!=nullptr){
            for(int j=0;j<cols;++j){
                delete colHeaders[j];
            }
            delete[] colHeaders;
            colHeaders=nullptr;
        }
    }

    Matrix(const Matrix& other){//深拷貝，避免回傳時double delete
        rows=other.rows;
        cols=other.cols;
        terms=0;
        headerCount=0;
        rowHeaders=nullptr;
        colHeaders=nullptr;
        initHeaders();

        if(other.rowHeaders!=nullptr){
            for(int i=0;i<rows;i++){
                MatrixNode* head=other.rowHeaders[i];
                if(head==nullptr){
                    continue;
                }
                MatrixNode* cur=head->rowLink;
                while(cur!=head){
                    insertTerm(cur->row,cur->col,cur->value);
                    cur=cur->rowLink;
                }
            }
        }
    }

    Matrix& operator=(const Matrix& other){//拷貝指派：先清舊的再深拷貝
        if(this==&other){
            return *this;
        }

        if(rowHeaders!=nullptr){
            for(int i=0;i<rows;i++){
                MatrixNode* headNode=rowHeaders[i];
                if(headNode!=nullptr){
                    MatrixNode* cur=headNode->rowLink;
                    while(cur!=headNode){
                        MatrixNode* next=cur->rowLink;
                        delete cur;
                        cur=next;
                    }
                    delete headNode;
                }
            }
            delete[] rowHeaders;
            rowHeaders=nullptr;
        }

        if(colHeaders!=nullptr){
            for(int j=0;j<cols;j++){
                delete colHeaders[j];
            }
            delete[] colHeaders;
            colHeaders=nullptr;
        }

        rows=other.rows;
        cols=other.cols;
        terms=0;
        headerCount=0;
        initHeaders();

        if(other.rowHeaders!=nullptr){
            for(int i=0;i<rows;i++){
                MatrixNode* head=other.rowHeaders[i];
                if(head==nullptr){
                    continue;
                }
                MatrixNode* cur=head->rowLink;
                while(cur!=head){
                    insertTerm(cur->row,cur->col,cur->value);
                    cur=cur->rowLink;
                }
            }
        }

        return *this;
    }

    void insertTerm(int r,int c,int v){
        if(r<0||r>=rows||c<0||c>=cols){
            return;
        }
        if(v==0){
            return;
        }
        MatrixNode* node=new MatrixNode(r,c,v);

        //1.接進第r列的環狀串列
        MatrixNode* rowHead=rowHeaders[r];
        MatrixNode* prevRow=rowHead;
        MatrixNode* curRow=rowHead->rowLink;
        while(curRow!=rowHead&&curRow->col<c){
            prevRow=curRow;
            curRow=curRow->rowLink;
        }
        node->rowLink=curRow;
        prevRow->rowLink=node;

        //2.接進第c欄的環狀串列
        MatrixNode* colHead=colHeaders[c];
        MatrixNode* prevCol=colHead;
        MatrixNode* curCol=colHead->colLink;
        while(curCol!=colHead&&curCol->row<r){
            prevCol=curCol;
            curCol=curCol->colLink;
        }
        node->colLink=curCol;
        prevCol->colLink=node;

        terms=terms+1;
    }

    //功能
    Matrix transpose(){//建立新的轉置矩陣
        Matrix result(cols,rows);

        if(rowHeaders==nullptr){
            return result;
        }

        for(int i=0;i<rows;i++){
            MatrixNode* headNode=rowHeaders[i];
            if(headNode==nullptr){
                continue;
            }
            MatrixNode* cur=headNode->rowLink;
            while(cur!=headNode){
                result.insertTerm(cur->col,cur->row,cur->value);
                cur=cur->rowLink;
            }
        }

        return result;
    }

    Matrix add(const Matrix& b){//矩陣加法：維度要一樣，同座標相加非零才存
        if(rows!=b.rows||cols!=b.cols){
            return Matrix(0,0);
        }
        Matrix result(rows,cols);

        for(int i=0;i<rows;i++){
            MatrixNode* headA=rowHeaders[i];
            MatrixNode* curA=headA->rowLink;
            while(curA!=headA){
                result.insertTerm(curA->row,curA->col,curA->value);
                curA=curA->rowLink;
            }
        }

        for(int i=0;i<b.rows;i++){
            MatrixNode* headB=b.rowHeaders[i];
            MatrixNode* curB=headB->rowLink;
            while(curB!=headB){
                int sum=curB->value;
                MatrixNode* headR=result.rowHeaders[curB->row];
                MatrixNode* prevR=headR;
                MatrixNode* curR=headR->rowLink;
                while(curR!=headR&&curR->col<curB->col){
                    prevR=curR;
                    curR=curR->rowLink;
                }
                if(curR!=headR&&curR->col==curB->col){
                    sum=curR->value+curB->value;
                    //先列圈拔掉舊節點，後決定是否插回合併後值
                    prevR->rowLink=curR->rowLink;
                    MatrixNode* headC=result.colHeaders[curB->col];
                    MatrixNode* prevC=headC;
                    MatrixNode* curC=headC->colLink;
                    while(curC!=headC&&curC!=curR){
                        prevC=curC;
                        curC=curC->colLink;
                    }
                    if(curC==curR){
                        prevC->colLink=curR->colLink;
                    }

                    delete curR;
                    result.terms=result.terms-1;
                }
                if(sum!=0){
                    result.insertTerm(curB->row,curB->col,sum);
                }
                curB=curB->rowLink;
            }
        }

        return result;
    }

    Matrix sub(const Matrix& b){//矩陣減法(維度須一致)
        if(rows!=b.rows||cols!=b.cols){
            return Matrix(0,0);
        }
        Matrix result(rows,cols);

        for(int i=0;i<rows;i++){
            MatrixNode* headA=rowHeaders[i];
            MatrixNode* curA=headA->rowLink;
            while(curA!=headA){
                result.insertTerm(curA->row,curA->col,curA->value);
                curA=curA->rowLink;
            }
        }

        for(int i=0;i<b.rows;i++){
            MatrixNode* headB=b.rowHeaders[i];
            MatrixNode* curB=headB->rowLink;
            while(curB!=headB){
                int diff=0-curB->value;
                MatrixNode* headR=result.rowHeaders[curB->row];
                MatrixNode* prevR=headR;
                MatrixNode* curR=headR->rowLink;
                while(curR!=headR&&curR->col<curB->col){
                    prevR=curR;
                    curR=curR->rowLink;
                }
                if(curR!=headR&&curR->col==curB->col){
                    diff=curR->value-curB->value;
                    prevR->rowLink=curR->rowLink;

                    MatrixNode* headC=result.colHeaders[curB->col];
                    MatrixNode* prevC=headC;
                    MatrixNode* curC=headC->colLink;
                    while(curC!=headC&&curC!=curR){
                        prevC=curC;
                        curC=curC->colLink;
                    }
                    if(curC==curR){
                        prevC->colLink=curR->colLink;
                    }

                    delete curR;
                    result.terms=result.terms-1;
                }
                if(diff!=0){
                    result.insertTerm(curB->row,curB->col,diff);
                }
                curB=curB->rowLink;
            }
        }

        return result;
    }

    Matrix mul(const Matrix& b){//矩陣乘法：A的cols需等於B的rows
        if(cols!=b.rows){
            return Matrix(0,0);
        }
        Matrix result(rows,b.cols);

        for(int i=0;i<rows;i++){
            MatrixNode* headA=rowHeaders[i];
            if(headA->rowLink==headA){
                continue;
            }
            for(int j=0;j<b.cols;j++){
                MatrixNode* headB=b.colHeaders[j];
                MatrixNode* curA=headA->rowLink;
                MatrixNode* curB=headB->colLink;
                int sum=0;

                //排好序，用雙指標對齊同一中間索引
                while(curA!=headA&&curB!=headB){
                    if(curA->col==curB->row){
                        sum=sum+curA->value*curB->value;
                        curA=curA->rowLink;
                        curB=curB->colLink;
                    }else if(curA->col<curB->row){
                        curA=curA->rowLink;
                    }else{
                        curB=curB->colLink;
                    }
                }

                if(sum!=0){
                    result.insertTerm(i,j,sum);
                }
            }
        }

        return result;
    }
};

istream& operator>>(istream& is,Matrix& m){
    int r=0;
    int c=0;
    int numTerms=0;

    if(!(is>>r>>c>>numTerms)){
        return is;
    }

    //如先前存在表頭 先用舊的行列大小清除後重建 避免記憶體洩漏
    if(m.rowHeaders!=nullptr){
        for(int i=0;i<m.rows;++i){
            MatrixNode* headNode=m.rowHeaders[i];
            if(headNode!=nullptr){
                MatrixNode* cur=headNode->rowLink;
                while(cur!=headNode){
                    MatrixNode* next=cur->rowLink;
                    delete cur;
                    cur=next;
                }
                delete headNode;
            }
        }
        delete[] m.rowHeaders;
        m.rowHeaders=nullptr;
    }

    if(m.colHeaders!=nullptr){
        for(int j=0;j<m.cols;++j){
            delete m.colHeaders[j];
        }
        delete[] m.colHeaders;
        m.colHeaders=nullptr;
    }

    m.rows=r;//舊的清除後改維度 避免新資料漏刪或越界
    m.cols=c;
    m.terms=0;
    m.initHeaders();

    for(int k=0;k<numTerms;++k){
        int rowIdx=0;
        int colIdx=0;
        int val=0;
        if(is>>rowIdx>>colIdx>>val){
            m.insertTerm(rowIdx,colIdx,val);
        }
    }

    return is;
}

ostream& operator<<(ostream& os,const Matrix& m){
    os<<"Rows: "<<m.rows<<", Cols: "<<m.cols<<", Terms: "<<m.terms<<"\n";

    if(m.rowHeaders==nullptr){
        return os;
    }

    for(int i=0;i<m.rows;++i){
        MatrixNode* headNode=m.rowHeaders[i];
        if(headNode==nullptr){
            continue;
        }
        MatrixNode* cur=headNode->rowLink;//跳過表頭本身從第一個真節點開始
        while(cur!=headNode){
            os<<"("<<cur->row<<", "<<cur->col<<") = "<<cur->value<<"\n";
            cur=cur->rowLink;
        }
    }

    return os;
}

int main(){
    Matrix A(0,0);
    cout<<"輸入矩陣A / Input Matrix A (rows cols terms, then r c v):\n";
    if(!(cin>>A)){
        cout<<"讀取A失敗 / Failed to read Matrix A.\n";
        return 0;
    }

    int op=0;
    while(true){
        cout<<"\n選單 / Menu: 1(+)  2(-)  3(*)  4(轉置/Transpose)  5(離開/Exit)\n";
        cout<<"選擇 / Choice: ";
        if(!(cin>>op)){
            cin.clear();
            cin.ignore(10000,'\n');
            cout<<"輸入無效 / Invalid input.\n";
            continue;
        }

        switch(op){
            case 1:{
                Matrix B(0,0);
                cout<<"輸入矩陣B / Input Matrix B:\n";
                if(!(cin>>B)){
                    cout<<"讀取B失敗 / Failed to read Matrix B.\n";
                    break;
                }
                Matrix C=A.add(B);
                cout<<"結果 / Result (A + B):\n"<<C<<"\n";
                break;
            }
            case 2:{
                Matrix B(0,0);
                cout<<"輸入矩陣B / Input Matrix B:\n";
                if(!(cin>>B)){
                    cout<<"讀取B失敗 / Failed to read Matrix B.\n";
                    break;
                }
                Matrix C=A.sub(B);
                cout<<"結果 / Result (A - B):\n"<<C<<"\n";
                break;
            }
            case 3:{
                Matrix B(0,0);
                cout<<"輸入矩陣B / Input Matrix B:\n";
                if(!(cin>>B)){
                    cout<<"讀取B失敗 / Failed to read Matrix B.\n";
                    break;
                }
                Matrix C=A.mul(B);
                cout<<"結果 / Result (A * B):\n"<<C<<"\n";
                break;
            }
            case 4:{
                Matrix T=A.transpose();
                cout<<"結果 / Result (Transpose of A):\n"<<T<<"\n";
                break;
            }
            case 5:{
                cout<<"離開 / Exit.\n";
                return 0;
            }
            default:{
                cout<<"無效選項 / Unknown option.\n";
                break;
            }
        }
    }
}