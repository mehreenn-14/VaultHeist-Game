#include "EventLog.h"
#include <iostream>
using namespace std;

AVLTreeEvent::AVLTreeEvent()
{
	type = 0;
	nodeId = 0;
	otherNodeId = 0;
	parentId = 0;
	side = EVENT_SIDE_ROOT;
	key = 0;
	result = 0;
	oldValue = 0;
	newValue = 0;
	rotation = EVENT_ROT_NONE;
	mode = 0;
}

EventLog::EventLog()
{
	events = new AVLTreeEvent[EVENT_LOG_CAPACITY];
	count = 0;
	droppedCount = 0;
	recording = true;
}

EventLog::~EventLog()
{
	delete[] events;
}

EventLog::EventLog(const EventLog& other)
{
	events = new AVLTreeEvent[EVENT_LOG_CAPACITY];
	count = other.count;
	droppedCount = other.droppedCount;
	recording = other.recording;
	for (int i = 0; i < count; i++)
	{
		events[i] = other.events[i];
	}
}

EventLog& EventLog::operator=(const EventLog& other)
{
	if (this != &other)
	{
		count = other.count;
		droppedCount = other.droppedCount;
		recording = other.recording;
		for (int i = 0; i < count; i++)
		{
			events[i] = other.events[i];
		}
	}
	return *this;
}

void EventLog::clear()
{
	count = 0;
	droppedCount = 0;
}

bool EventLog::add(const AVLTreeEvent& event)
{
	if (!recording)
	{
		return true;
	}

	if (count >= EVENT_LOG_CAPACITY)
	{
		droppedCount++;
		if (droppedCount == 1)
		{
			cerr << "[EventLog] Warning: event log capacity (" << EVENT_LOG_CAPACITY
				<< ") exceeded; new events dropped!" << endl;
		}
		return false;
	}

	events[count] = event;
	count++;
	return true;
}

const AVLTreeEvent* EventLog::getEvent(int index) const
{
	if (index < 0 || index >= count)
	{
		return nullptr;
	}
	return &events[index];
}

int EventLog::getCount() const
{
	return count;
}

int EventLog::getDroppedCount() const
{
	return droppedCount;
}

void EventLog::setRecording(bool enabled)
{
	recording = enabled;
}

bool EventLog::isRecording() const
{
	return recording;
}

string EventLog::eventTypeName(int type) const
{
	switch (type)
	{
	case EVENT_VISIT:
		return "VISIT";
	case EVENT_COMPARE:
		return "COMPARE";
	case EVENT_INSERT:
		return "INSERT";
	case EVENT_UNLINK:
		return "UNLINK";
	case EVENT_SWAP_VALUE:
		return "SWAP_VALUE";
	case EVENT_ROTATE:
		return "ROTATE";
	case EVENT_UPDATE_HEIGHT:
		return "UPDATE_HEIGHT";
	case EVENT_UPDATE_SIZE:
		return "UPDATE_SIZE";
	case EVENT_BALANCE_ALERT:
		return "BALANCE_ALERT";
	case EVENT_DONE:
		return "DONE";
	case EVENT_HIGHLIGHT_SUBTREE:
		return "HIGHLIGHT_SUBTREE";
	case EVENT_DUPLICATE:
		return "DUPLICATE";
	default:
		return "UNKNOWN";
	}
}
