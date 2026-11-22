#include"nodearray.h"
#include<iostream>
using namespace std;

Nodearray::Nodearray()
{
	size = 0;
	capacity = 20;
	data = new int[capacity];
}
Nodearray::~Nodearray()
{
	delete[] data;
}

Nodearray::Nodearray(const Nodearray& a)
{
	size = a.size;
	capacity = a.capacity;
	data = new int[capacity];
	for (int i = 0; i < size; i++)
	{
		data[i] = a.data[i];
	}
}
Nodearray& Nodearray::operator=(const Nodearray& a)
{
	if (this != &a)
	{
		delete[] data;
		size = a.size;
		capacity = a.capacity;
		data = new int[capacity];
		for (int i = 0; i < size; i++)
		{
			data[i] = a.data[i];
		}
	}
	return *this;
}
void Nodearray::resize()
{
	capacity = capacity * 2;
	int* newData = new int[capacity];
	for (int i = 0; i < size; i++)
	{
		newData[i] = data[i];
	}
	delete[] data; 
	data = newData;
}
void Nodearray::checksize(int id)
{
	if (size >= capacity)
	{
		resize();
	}
	data[size] = id;
	size = size + 1;
}
int Nodearray::getid(int i) const
{
	if (i >= 0 && i < size)
	{
		return data[i];
	}
	else
	{
		return -1;
	}
}

int Nodearray::getsize() const
{
	return size;
}
