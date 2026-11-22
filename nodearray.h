#pragma once 

class Nodearray
{
private:
	int* data;
	int size; //current number of nodes stored
	int capacity; //the total capacity of the nodes
public:
	Nodearray();

	~Nodearray();
	Nodearray(const Nodearray& a);
	Nodearray& operator=(const Nodearray& a);
	void resize();

	void checksize(int id);

	int getid(int i) const;

	int getsize() const;

};