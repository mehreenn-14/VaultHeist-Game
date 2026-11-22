#include"queue.h"
#include"TreeNode.h"
#include<iostream>
using namespace std;

void Queue::resizequeue()
{
	int oldcapacity = capacity;
	capacity = capacity * 2;
	TreeNode** newData = new TreeNode * [capacity];
	for (int i = 0; i < count; i++)
	{
		newData[i] = data[(front + i) % oldcapacity]; 
	}
	delete[] data;
	data = newData;
	front = 0;
	rear = count - 1;
}
Queue::Queue()
{
	capacity = 20;
	data = new TreeNode * [capacity];
	front = 0;
	rear = -1;
	count = 0;
}
Queue::~Queue()
{
	delete[] data;
}

bool Queue::isEmpty() const
{
	return count == 0;
}

void Queue::enqueue(TreeNode* node)
{

	if (count >= capacity)
	{
		resizequeue();
	}
	rear = (rear + 1) % capacity;

	data[rear] = node;
	count = count + 1;
}


TreeNode* Queue::dequeue()
{
	if (isEmpty())
	{
		return nullptr;
	}
	TreeNode* poppednode = data[front];
	front = (front + 1) % capacity;
	count = count - 1;
	return poppednode;
}





