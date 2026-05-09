#include<iostream>
#include<vector>
class Shape{
    public:
    virtual ~Shape(){}
    virtual int Rank() const = 0;
    virtual int Dim(int i) const = 0;
    virtual void Print() const = 0;
};
class Scalar: public Shape{
    public:
    int Rank() const override { return 0; }
    int Dim(int i) const override { return 1;}
    void Print() const override { std::cout << "Scalar" <<Rank()<<Dim(0)<<std::endl;}
};
class Vector: public Shape{
    public:
    int Rank() const override { return 1; }
    int Dim(int i) const override { return 2;}
    void Print() const override { std::cout << "Vector" <<Rank()<<Dim(0)<<std::endl;}
};
class Matrix: public Shape{
    public:
    int Rank() const override { return 2; }
    int Dim(int i) const override { return 3;}
    void Print() const override { std::cout << "Matrix" <<Rank()<<Dim(0)<<std::endl;}
};
int main(){
    std::vector<Shape*> Shapes;
    Scalar s;
    Vector v;
    Matrix m;
    Shapes.push_back(&s);
    Shapes.push_back(&v);
    Shapes.push_back(&m);
    for(int i=0;i<=Shapes.size();i++){
        Shapes[i]->Print();
    }
}
