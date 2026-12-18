//The Curiously Recurring Template Pattern (CRTP) is a powerful C++ design idiom
//  where a class derives from a base class template, 
// using the derived class itself as the template argument.
//used to achieve static polymorphism (compile-time polymorphism).
//  This eliminates the runtime overhead of virtual function tables (vtable) and pointers (vptr), 
// enabling the compiler to inline function calls for maximum execution speed.

#include <iostream>

template<typename derived>
class marketParser
{
public:
	void publishmarketdata(const char* dat)
	{
		static_cast<derived*>(this)->newyorkparserdat(dat);
     }
	
};
class newyorkmktParser :public marketParser<newyorkmktParser>
{
public:
	void newyorkparserdat(const char* data)
	{
		std::cout << "derived newyork pars data:" << data << std::endl;
	}
};

int main()
{
	std::cout << "Hello World!\n" << std::endl;

	newyorkmktParser np;
	const char* dat = "market data";
	np.publishmarketdata(dat);
	return 0;
}
/*
#include <iostream>

// 1. Base class template taking the Derived type as a parameter
template <typename Derived>
class Shape {
public:
    void draw() const {
        // Cast 'this' to the derived type at compile time
        static_cast<const Derived*>(this)->drawImpl();
    }

protected:
    // Protected constructor prevents accidental instantiation of Base directly
    Shape() = default;
};

// 2. Derived classes pass themselves to the Base template
class Circle : public Shape<Circle> {
public:
    void drawImpl() const {
        std::cout << "Drawing a Circle\n";
    }
};

class Square : public Shape<Square> {
public:
    void drawImpl() const {
        std::cout << "Drawing a Square\n";
    }
};

// Helper function accepting any Shape via template
template <typename T>
void render(const Shape<T>& shape) {
    shape.draw();
}

int main() {
    Circle c;
    Square s;

    render(c); // Outputs: Drawing a Circle
    render(s); // Outputs: Drawing a Square

    return 0;
}
*/