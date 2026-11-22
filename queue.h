#pragma once 
#include"nodearray.h"
#include"TreeNode.h"


class Queue
{
public:
	TreeNode** data;
	int capacity;
	int count;
	int front;
	int rear;

	void resizequeue();
	Queue();
	~Queue();
	Queue(const Queue& other) = delete;
	Queue& operator=(const Queue& other) = delete;
	bool isEmpty() const;
	void enqueue(TreeNode* node);
	TreeNode* dequeue();
};
