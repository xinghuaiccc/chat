


#include "commconnectpool.h"
#include "publicpool.h"

// 线程安全的懒汉单例函数接口
ConnectionPool* ConnectionPool::getConnectionPool()
{
	static ConnectionPool pool; // lock和unlock
	return &pool;
}

ConnectionPool::~ConnectionPool()
{
	// 在对象销毁时确保资源被释放
	Close();
}

// 从配置文件中加载配置项
bool ConnectionPool::loadConfigFile()
{
	FILE* pf = fopen("./mysql.ini", "r");
	if (pf == nullptr)
	{
		LOG("mysql.ini file is not exist!");
		return false;
	}

	while (!feof(pf))
	{
		char line[1024] = { 0 };
		fgets(line, 1024, pf);
		string str = line;
		int idx = str.find('=', 0);
		if (idx == -1) // 无效的配置项
		{
			continue;
		}

		// password=123456\n
		int endidx = str.find('\n', idx);
		string key = str.substr(0, idx);
		string value = str.substr(idx + 1, endidx - idx - 1);

		if (key == "ip")
		{
			_ip = value;
		}
		else if (key == "port")
		{
			_port = atoi(value.c_str());
		}
		else if (key == "username")
		{
			_username = value;
		}
		else if (key == "password")
		{
			_password = value;
		}
		else if (key == "dbname")
		{
			_dbname = value;
		}
		else if (key == "initSize")
		{
			_initSize = atoi(value.c_str());
		}
		else if (key == "maxSize")
		{
			_maxSize = atoi(value.c_str());
		}
		else if (key == "maxIdleTime")
		{
			_maxIdleTime = atoi(value.c_str());
		}
		else if (key == "connectionTimeOut")
		{
			_connectionTimeout = atoi(value.c_str());
		}
	}
	fclose(pf);
	return true;
}

// 连接池的构造
ConnectionPool::ConnectionPool()
{
	_is_running = true;

	// 加载配置项了
	if (!loadConfigFile())
	{
		return;
	}

	// 创建初始数量的连接
	for (int i = 0; i < _initSize; ++i)
	{
		Connection* p = new Connection();
		p->connect(_ip, _port, _username, _password, _dbname);
		p->refreshAliveTime(); // 刷新一下开始空闲的起始时间
		_connectionQue.push(p);
		_connectionCnt++;
	}
	std::cout << _connectionCnt << " 个初始连接已创建" << std::endl;

	// // 启动一个新的线程，作为连接的生产者 linux thread => pthread_create
	// thread produce(std::bind(&ConnectionPool::produceConnectionTask, this));
	// produce.detach();

	// // 启动一个新的定时线程，扫描超过maxIdleTime时间的空闲连接，进行对于的连接回收
	// thread scanner(std::bind(&ConnectionPool::scannerConnectionTask, this));
	// scanner.detach();

	// 启动生产者线程
	_produceThread = thread(std::bind(&ConnectionPool::produceConnectionTask, this));

	// 启动定时扫描线程
	_scannerThread = thread(std::bind(&ConnectionPool::scannerConnectionTask, this));

}

void ConnectionPool::Close()
{
	// std::cout << "数据库连接池正在关闭...." << std::endl;

	// 仅在首次调用时执行关闭逻辑
	bool expected = true;
	if (_is_running.compare_exchange_strong(expected, false))  // 将 _is_running 从 true 设置为 false
	{
		// 唤醒所有可能在等待的线程
		cv.notify_all();

		// std::cout << "等待工作线程结束..." << std::endl;
		// 等待所有工作线程结束
		if (_produceThread.joinable())
		{
			_produceThread.join();
			// std::cout << "生产线程已结束。" << std::endl;
		}
		// else
		// {
		// 	std::cout << "生产线程未启动或已结束。" << std::endl;
		// }
		if (_scannerThread.joinable())
		{
			_scannerThread.join();
		}
		// else
		// {
		// 	std::cout << "扫描线程未启动或已结束。" << std::endl;
		// }

		// 清空连接队列
		unique_lock<mutex> lock(_queueMutex);
		while (!_connectionQue.empty())
		{
			Connection* p = _connectionQue.front();
			_connectionQue.pop();
			delete p;
		}
		_connectionCnt = 0;
		// std::cout << "数据库连接池已关闭。" << std::endl;
	}
}

void ConnectionPool::produceConnectionTask()
{
	while (_is_running)
	{
		unique_lock<mutex> lock(_queueMutex);

		// 使用谓词来等待
		// 唤醒条件：队列为空 或者 连接池已关闭
		cv.wait(lock, [&]() {
			return !_connectionQue.empty() || !_is_running;
		});

		// 被唤醒后，首先检查是否是因为关闭操作
		if (!_is_running)
		{
			break;
		}

		// 如果队列不为空，则继续等待
		if (!_connectionQue.empty())
		{
			continue;
		}

		// 只有在队列为空且连接池仍在运行时才生产连接
		if (_connectionCnt < _maxSize)
		{
			Connection* p = new Connection();
			p->connect(_ip, _port, _username, _password, _dbname);
			p->refreshAliveTime();
			_connectionQue.push(p);
			_connectionCnt++;
			cv.notify_one(); // 通知消费者
		}
	}
}

// 给外部提供接口，从连接池中获取一个可用的空闲连接
shared_ptr<Connection> ConnectionPool::getConnection()
{
	unique_lock<mutex> lock(_queueMutex);
	while (_connectionQue.empty())
	{
		// sleep
		if (cv_status::timeout == cv.wait_for(lock, chrono::milliseconds(_connectionTimeout)))
		{
			if (_connectionQue.empty())
			{
				LOG("获取空闲连接超时了...获取连接失败!");
				return nullptr;
			}
		}
	}

	/*
	shared_ptr智能指针析构时，会把connection资源直接delete掉，相当于
	调用connection的析构函数，connection就被close掉了。
	这里需要自定义shared_ptr的释放资源的方式，把connection直接归还到queue当中
	*/
	shared_ptr<Connection> sp(_connectionQue.front(),
		[&](Connection* pcon)
		{
			// 这里是在服务器应用线程中调用的，所以一定要考虑队列的线程安全操作
			unique_lock<mutex> lock(_queueMutex);
			pcon->refreshAliveTime(); // 刷新一下开始空闲的起始时间
			_connectionQue.push(pcon);
		});

	_connectionQue.pop();
	cv.notify_one();  // 消费完连接以后，通知生产者线程检查一下，如果队列为空了，赶紧生产连接

	return sp;
}

// 扫描超过maxIdleTime时间的空闲连接，进行对于的连接回收
void ConnectionPool::scannerConnectionTask()
{
	// 通过休眠来模拟定时效果
	std::this_thread::sleep_for(std::chrono::seconds(1));
	// for (;;)
	while (_is_running)
	{

		// 扫描整个队列，释放多余的连接
		unique_lock<mutex> lock(_queueMutex);
		while (_connectionCnt > _initSize)
		{
			Connection* p = _connectionQue.front();
			if (p->getAliveeTime() >= (_maxIdleTime * 1000))
			{
				_connectionQue.pop();
				_connectionCnt--;
				delete p; // 调用~Connection()释放连接
			}
			else
			{
				break; // 队头的连接没有超过_maxIdleTime，其它连接肯定没有
			}
		}
	}
}