#include "core/stack.h"
#include "core/TreeNode.h"
#include<iostream>
using namespace std;

void Stack::resizestack() {
	capacity = capacity * 2;
	TreeNode** newData = new TreeNode * [capacity];
	for (int i = 0; i <= top; i++)
	{
		newData[i] = data[i];
	}
	delete[] data; 
	data = newData;
}

Stack::Stack()
{
	capacity = 20;
	data = new TreeNode * [capacity];
	top = -1;
}

Stack::~Stack()
{

	delete[] data;

}


bool Stack::isEmpty() const
{
	return top == -1;
}

void Stack::push(TreeNode* node)
{
	if (top >= capacity - 1)
	{
		resizestack();
	}
	top = top + 1;
	data[top] = node;
}

TreeNode* Stack::pop()
{
	if (isEmpty())
	{
		return nullptr;
	}

	TreeNode* poppedNode = data[top];
	top = top - 1;
	return poppedNode;
}


TreeNode* Stack::peek() const
{
	if (isEmpty())
	{
		return nullptr;
	}
	return data[top];
}