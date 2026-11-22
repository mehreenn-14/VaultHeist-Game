#pragma once
#include <string>

const int EVENT_LOG_CAPACITY = 8192;

const int EVENT_VISIT = 1;
const int EVENT_COMPARE = 2;
const int EVENT_INSERT = 3;
const int EVENT_UNLINK = 4;
const int EVENT_SWAP_VALUE = 5;
const int EVENT_ROTATE = 6;
const int EVENT_UPDATE_HEIGHT = 7;
const int EVENT_UPDATE_SIZE = 8;
const int EVENT_BALANCE_ALERT = 9;
const int EVENT_DONE = 10;
const int EVENT_HIGHLIGHT_SUBTREE = 11;
const int EVENT_DUPLICATE = 12;

const int EVENT_ROT_NONE = -1;

const int HIGHLIGHT_VISITED = 1;
const int HIGHLIGHT_SKIPPED = 2;
const int HIGHLIGHT_RESULT = 3;

const int EVENT_SIDE_ROOT = 0;
const int EVENT_SIDE_LEFT = 1;
const int EVENT_SIDE_RIGHT = 2;

struct AVLTreeEvent
{
	int type;
	int nodeId;
	int otherNodeId;
	int parentId;
	int side;
	int key;
	int result;
	int oldValue;
	int newValue;
	int rotation;
	int mode;

	AVLTreeEvent();
};

class EventLog
{
public:
	EventLog();
	~EventLog();
	EventLog(const EventLog& other);
	EventLog& operator=(const EventLog& other);
	void clear();
	bool add(const AVLTreeEvent& event);
	const AVLTreeEvent* getEvent(int index) const;
	int getCount() const;
	int getDroppedCount() const;
	void setRecording(bool enabled);
	bool isRecording() const;
	std::string eventTypeName(int type) const;

private:
	AVLTreeEvent* events;
	int count;
	int droppedCount;
	bool recording;
};
