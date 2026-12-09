#pragma once 
#include"nodearray.h"
#include"TreeNode.h"


class Stack
{
public:

	TreeNode** data;
	int top;
	int capacity;

	void resizestack();
	Stack();
	~Stack();
	Stack(const Stack& other) = delete;
	Stack& operator=(const Stack& other) = delete;
	bool isEmpty() const;
	void push(TreeNode* node);
	TreeNode* pop();
	TreeNode* peek() const;
};
