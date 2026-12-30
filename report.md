# 41443109 
#### homework4
## 解題說明
### 1. 核心設計想法
#### 本題要求在C++中以雙表頭環狀串列(正交串列) 實作`Matrix`稀疏陣列類別，透過手動指標管理、深拷貝機制，實現陣列的儲存，加法、減法、乘法、轉置功能以及重複輸入覆蓋
* **儲存結構**：以`MatrixNode`儲存三元組`(row, col, value)`與`rowLink`、`colLink`雙向環狀指標；`rowHeaders`與`colHeaders` 兩組表頭陣列，空列／空欄皆指回各自表頭，並於`insertTerm`過濾零值與越界座標、維持行列的排序。
* **記憶體與拷貝管理**：在 `~Matrix()` 與 `operator>>` 重建前依舊維度逐節點 `delete`；另實作拷貝建構子與 `operator=` 深拷貝，避免回傳物件時複製時出現懸空指標與重複釋放。
* **矩陣加減法**：先檢查 `rows` 與 `cols` 是否一致，將 `A` 複製至結果矩陣後走訪 `B` 的非零節點；同座標合併時先從列圈與欄圈卸除舊節點並更新 `terms`，僅在計算後非零時重新插入。
* **矩陣乘法**：`mul` 檢查 `cols == b.rows`，以 `A` 的行配合 `B` 的 `colHeaders` 列做雙指標內積。
* **矩陣轉置**：`transpose` 建立 `Matrix(cols, rows)`，將 `(row, col, value)` 交換為 `(col, row, value)` 後重新插入。

### 2. 範例說明
以稀疏矩陣 $A$（$3 X 3$，非零項 `(0,0)=2, (0,2)=4, (1,2)=1`）與 $B$ 為例：
* 輸入格式：先輸入 `rows cols terms`，隨後每行輸入一組 `row col value`；主程式先讀入 $A$，再於選單選擇 `1(+)`、`2(-)`、`3(*)`、`4(Transpose)` 或 `5(Exit)`（選 `1`、`2`、`3` 時再輸入 $B$）。
* 加減法：當 $B$ 為 `3 3 2`（`(0,2)=-4, (2,1)=6`）時，$A + B$ 中 `(0,2)` 抵銷為 0 不保留，結果為 3 項；減法若扣掉同座標非零項，歸零節點同樣會被剔除。
* 乘法：$A X B$（$B$ 為 `3 2 2`，`(0,1)=3, (2,0)=5`）輸出 $3 X 2$ 矩陣。
* 轉置：`Transpose` 則直接將 $A$ 的 `(0,2)=4`、`(1,2)=1` 轉為 `(2,0)=4`、`(2,1)=1`。

## 程式實作 
以下為主程式碼:
```cpp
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
```  

## 效能分析
設矩陣 $A$ 維度為 $r_A * c_A$、非零項為 $t_A$，矩陣 $B$ 維度為 $r_B * c_B$、非零項為 $t_B$：

1. 時間複雜度：
   * `insertTerm`：最差 $O(r + c + t)$（需沿列與欄環狀串列找插入位置）
   * `transpose`：$O(r + t)$
   * `add` / `sub`：最差 $O(r \cdot t_A + t_B \cdot (t_A + t_B))$（複製 $A$ 後逐項對齊列／欄並可能卸除舊節點）
   * `mul`：最差 $O(r_A \cdot c_B \cdot (t_A + t_B))$（外層掃列與欄，內層以雙指標對齊同索引內積）
2. 空間複雜度：
   * 表頭陣列：$O(r + c)$
   * 節點儲存：存放結果時最差 $O(t_A + t_B)$、`mul` 為$O(r_A \cdot c_B)$
## 測試與驗證
| 測試案例 | 輸入參數 ($A, B$, 選單) | 預期輸出 | 實際輸出 |
|---|---|---|---|
| 測試一 | $A$: `3 3 3` (`(0,0)=2, (0,2)=4, (1,2)=1`)<br>$B$: `3 3 2` (`(0,2)=-4, (2,1)=6`)<br>選項 `1` (`A + B`) | `Rows: 3, Cols: 3, Terms: 3`<br>`(0,0)=2, (1,2)=1, (2,1)=6` | `Rows: 3, Cols: 3, Terms: 3`<br>`(0,0)=2, (1,2)=1, (2,1)=6` |
| 測試二 | $A$: 同上<br>$B$: `3 3 2` (`(0,0)=2, (1,2)=1`)<br>選項 `2` (`A - B`) | `Rows: 3, Cols: 3, Terms: 1`<br>`(0,2)=4` | `Rows: 3, Cols: 3, Terms: 1`<br>`(0,2)=4` |
| 測試三 | $A$: 同上<br>$B$: `3 2 2` (`(0,1)=3, (2,0)=5`)<br>選項 `3` (`A * B`) | `Rows: 3, Cols: 2, Terms: 3`<br>`(0,0)=20, (0,1)=6, (1,0)=5` | `Rows: 3, Cols: 2, Terms: 3`<br>`(0,0)=20, (0,1)=6, (1,0)=5` |
| 測試四 | $A$: 同上<br>選項 `4` (`Transpose`) | `Rows: 3, Cols: 3, Terms: 3`<br>`(0,0)=2, (2,0)=4, (2,1)=1` | `Rows: 3, Cols: 3, Terms: 3`<br>`(0,0)=2, (2,0)=4, (2,1)=1` |
| 測試五 | $A$: 同上<br>$B$: `2 2 1` (`(0,0)=1`)<br>選項 `1` (`A + B`, 維度不合) | `Rows: 0, Cols: 0, Terms: 0` | `Rows: 0, Cols: 0, Terms: 0` |

### 編譯與執行指令

```shell
$ g++ -std=c++17 -o matrix main.cpp
$ ./matrix
``` 
### 結論
1. 程式能正確執行稀疏矩陣之加法、減法、乘法、轉置及選單操作。
2. 在維度不合與同座標抵銷歸零輸入下，雙表頭環狀串列仍能正常執行並剔除零值，無出現懸空指標或記憶體崩潰。
3. 測試案例涵蓋常規運算與邊界條件，驗證了正交串列走訪、深拷貝與記憶體回收的正確性。
## 效能量測
* **執行時間**：一般稀疏矩陣測試規模較小，運算與輸出皆即時完成，無明顯延遲。
* **記憶體管理**：透過雙表頭環狀串列按需配置節點，並於解構子、重建與拷貝指派中逐一釋放節點及表頭陣列，避免手動擴容與重複釋放。
## 心得討論
本次作業使用雙表頭環狀串列實現稀疏矩陣，對我來說最容易出錯的部分在於行列同時串接時的指標更新，以及和前次作業三一樣回傳暫存物件造成的懸空指標、重複釋放，需要再額外製作拷貝建構子，程式才能夠正常執行。  
這次作業相較於前面的作業，雙環狀陣列的運作也是需要深入了解的部分，完成了這份作業也讓我對於指標、串列的運用更熟悉。
