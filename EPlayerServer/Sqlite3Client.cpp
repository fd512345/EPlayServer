#include "Sqlite3Client.h"
#include "Logger.h"

// 连接到SQLite数据库，通过参数获取数据库路径，返回连接结果
int CSqlite3Client::Connect(const KeyValue& args)
{
	auto it = args.find("host");  // 从参数中查找数据库路径（host键对应的值）
	if (it == args.end())return -1;  // 未找到数据库路径，返回-1
	if (m_db != NULL)return -2;  // 已连接数据库，返回-2
	int ret = sqlite3_open(it->second, &m_db);  // 打开数据库，获取数据库句柄
	if (ret != 0) {  // 打开失败
		TRACEE("connect failed:%d [%s]", ret, sqlite3_errmsg(m_db));  // 输出错误信息
		return -3;  // 返回-3表示打开失败
	}
	return 0;  // 连接成功，返回0
}

// 执行SQL语句（无结果返回），返回执行结果
int CSqlite3Client::Exec(const Buffer& sql)
{
	printf("sql={%s}\n", (char*)sql);  // 打印SQL语句
	if (m_db == NULL)return -1;  // 未连接数据库，返回-1
	int ret = sqlite3_exec(m_db, sql, NULL, this, NULL);  // 执行SQL语句
	if (ret != SQLITE_OK) {  // 执行失败
		printf("sql={%s}\n", (char*)sql);  // 打印SQL语句
		printf("Exec failed:%d [%s]\n", ret, sqlite3_errmsg(m_db));  // 输出错误信息
		return -2;  // 返回-2表示执行失败
	}
	return 0;  // 执行成功，返回0
}

// 执行SQL语句（有结果返回），将结果存入result，返回执行结果
int CSqlite3Client::Exec(const Buffer& sql, Result& result, const _Table_& table)
{
	char* errmsg = NULL;  // 错误信息指针
	if (m_db == NULL)return -1;  // 未连接数据库，返回-1
	printf("sql={%s}\n", (char*)sql);  // 打印SQL语句
	ExecParam param(this, result, table);  // 封装执行参数
	// 执行SQL语句，指定回调函数处理结果
	int ret = sqlite3_exec(m_db, sql, &CSqlite3Client::ExecCallback, (void*)&param, &errmsg);
	if (ret != SQLITE_OK) {  // 执行失败
		printf("sql={%s}\n", sql);  // 打印SQL语句
		printf("Exec failed:%d [%s]\n", ret, errmsg);  // 输出错误信息
		if (errmsg)sqlite3_free(errmsg);  // 释放错误信息内存
		return -2;  // 返回-2表示执行失败
	}
	if (errmsg)sqlite3_free(errmsg);  // 释放错误信息内存（若存在）
	return 0;  // 执行成功，返回0
}

// 开始数据库事务，返回操作结果
int CSqlite3Client::StartTransaction()
{
	if (m_db == NULL)return -1;  // 未连接数据库，返回-1
	// 执行BEGIN TRANSACTION语句开启事务
	int ret = sqlite3_exec(m_db, "BEGIN TRANSACTION", 0, 0, NULL);
	if (ret != SQLITE_OK) {  // 开启失败
		TRACEE("sql={BEGIN TRANSACTION}");  // 输出错误SQL语句
		TRACEE("BEGIN failed:%d [%s]", ret, sqlite3_errmsg(m_db));  // 输出错误信息
		return -2;  // 返回-2表示开启失败
	}
	return 0;  // 开启成功，返回0
}

// 提交数据库事务，返回操作结果
int CSqlite3Client::CommitTransaction()
{
	if (m_db == NULL)return -1;  // 未连接数据库，返回-1
	// 执行COMMIT TRANSACTION语句提交事务
	int ret = sqlite3_exec(m_db, "COMMIT TRANSACTION", 0, 0, NULL);
	if (ret != SQLITE_OK) {  // 提交失败
		TRACEE("sql={COMMIT TRANSACTION}");  // 输出错误SQL语句
		TRACEE("COMMIT failed:%d [%s]", ret, sqlite3_errmsg(m_db));  // 输出错误信息
		return -2;  // 返回-2表示提交失败
	}
	return 0;  // 提交成功，返回0
}

// 回滚数据库事务，返回操作结果
int CSqlite3Client::RollbackTransaction()
{
	if (m_db == NULL)return -1;  // 未连接数据库，返回-1
	// 执行ROLLBACK TRANSACTION语句回滚事务
	int ret = sqlite3_exec(m_db, "ROLLBACK TRANSACTION", 0, 0, NULL);
	if (ret != SQLITE_OK) {  // 回滚失败
		TRACEE("sql={ROLLBACK TRANSACTION}");  // 输出错误SQL语句
		TRACEE("ROLLBACK failed:%d [%s]", ret, sqlite3_errmsg(m_db));  // 输出错误信息
		return -2;  // 返回-2表示回滚失败
	}
	return 0;  // 回滚成功，返回0
}

// 关闭数据库连接，返回操作结果
int CSqlite3Client::Close()
{
	if (m_db == NULL)return -1;  // 未连接数据库，返回-1
	int ret = sqlite3_close(m_db);  // 关闭数据库连接
	if (ret != SQLITE_OK) {  // 关闭失败
		TRACEE("Close failed:%d [%s]", ret, sqlite3_errmsg(m_db));  // 输出错误信息
		return -2;  // 返回-2表示关闭失败
	}
	m_db = NULL;  // 重置数据库句柄为NULL
	return 0;  // 关闭成功，返回0
}

// 判断数据库是否处于连接状态，返回连接状态
bool CSqlite3Client::IsConnected()
{
	return m_db != NULL;  // 若数据库句柄不为NULL则返回true，否则返回false
}

// SQL执行结果回调函数（静态），用于转发到成员函数处理
int CSqlite3Client::ExecCallback(void* arg, int count, char** values, char** names)
{
	ExecParam* param = (ExecParam*)arg;  // 解析参数
	// 调用成员函数处理结果
	return param->obj->ExecCallback(param->result, param->table, count, names, values);
}

// 处理SQL执行结果，将结果存入result，返回处理结果
int CSqlite3Client::ExecCallback(Result& result, const _Table_& table, int count, char** names, char** values)
{
	PTable pTable = table.Copy();  // 复制表结构
	if (pTable == nullptr) {  // 复制失败
		printf("table %s error!\n", (const char*)(Buffer)table);  // 输出错误信息
		return -1;  // 返回-1表示复制失败
	}
	for (int i = 0; i < count; i++) {  // 遍历字段
		Buffer name = names[i];  // 获取字段名
		auto it = pTable->Fields.find(name);  // 在表结构中查找字段
		if (it == pTable->Fields.end()) {  // 未找到字段
			printf("table %s error!\n", (const char*)(Buffer)table);  // 输出错误信息
			return -2;  // 返回-2表示字段不存在
		}
		if (values[i] != NULL)  // 字段值不为NULL
			it->second->LoadFromStr(values[i]);  // 从字符串加载字段值
	}
	result.push_back(pTable);  // 将处理后的表数据加入结果集
	return 0;  // 处理成功，返回0
}

// _sqlite3_table_类的拷贝构造函数，复制表结构和字段
_sqlite3_table_::_sqlite3_table_(const _sqlite3_table_& table)
{
	Database = table.Database;  // 复制数据库名
	Name = table.Name;  // 复制表名
	for (size_t i = 0; i < table.FieldDefine.size(); i++)  // 复制字段定义
	{
		PField field = PField(new _sqlite3_field_(*(_sqlite3_field_*)table.FieldDefine[i].get()));
		FieldDefine.push_back(field);  // 添加字段到字段定义列表
		Fields[field->Name] = field;  // 添加字段到字段映射表
	}
}

// _sqlite3_table_类的析构函数
_sqlite3_table_::~_sqlite3_table_()
{
}

// 生成创建表的SQL语句，返回SQL语句
Buffer _sqlite3_table_::Create()
{	//CREATE TABLE IF NOT EXISTS 完整名 (字段1,字段2,...);
	//完整名 = 数据库.表名
	Buffer sql = "CREATE TABLE IF NOT EXISTS " + (Buffer)*this + "(\r\n";  // 构建SQL前缀
	for (size_t i = 0; i < FieldDefine.size(); i++) {  // 遍历字段定义
		if (i > 0)sql += ",";  // 字段间添加逗号分隔
		sql += FieldDefine[i]->Create();  // 添加字段定义SQL
	}
	sql += ");";  // 补充SQL后缀
	TRACEI("sql = %s", (char*)sql);  // 输出SQL语句
	return sql;  // 返回生成的SQL语句
}

// 生成删除表的SQL语句，返回SQL语句
Buffer _sqlite3_table_::Drop()
{
	Buffer sql = "DROP TABLE " + (Buffer)*this + ";";  // 构建删除表SQL语句
	TRACEI("sql = %s", (char*)sql);  // 输出SQL语句
	return sql;  // 返回生成的SQL语句
}

// 生成插入数据的SQL语句，根据values中的字段生成，返回SQL语句
Buffer _sqlite3_table_::Insert(const _Table_& values)
{	//INSERT INTO 完整名 (列1,...,列n) VALUES(值1,...,值n);
	Buffer sql = "INSERT INTO " + (Buffer)*this + " (";  // 构建SQL前缀
	bool isfirst = true;  // 标记是否为第一个字段
	for (size_t i = 0; i < values.FieldDefine.size(); i++) {  // 遍历字段定义
		if (values.FieldDefine[i]->Condition & SQL_INSERT) {  // 字段需要插入
			if (!isfirst)sql += ",";  // 非第一个字段前添加逗号
			else isfirst = false;  // 标记为非第一个字段
			sql += (Buffer)*values.FieldDefine[i];  // 添加字段名
		}
	}
	sql += ") VALUES (";  // 补充VALUES子句前缀
	isfirst = true;  // 重置标记
	for (size_t i = 0; i < values.FieldDefine.size(); i++) {  // 遍历字段定义
		if (values.FieldDefine[i]->Condition & SQL_INSERT) {  // 字段需要插入
			if (!isfirst)sql += ",";  // 非第一个值前添加逗号
			else isfirst = false;  // 标记为非第一个值
			sql += values.FieldDefine[i]->toSqlStr();  // 添加字段值
		}
	}
	sql += " );";  // 补充SQL后缀
	TRACEI("sql = %s", (char*)sql);  // 输出SQL语句
	return sql;  // 返回生成的SQL语句
}

// 生成删除数据的SQL语句，根据字段条件生成，返回SQL语句
Buffer _sqlite3_table_::Delete(const _Table_& values)
{// DELETE FROM 完整名 WHERE 条件
	Buffer sql = "DELETE FROM " + (Buffer)*this + " ";  // 构建SQL前缀
	Buffer Where = "";  // 条件字符串
	bool isfirst = true;  // 标记是否为第一个条件
	for (size_t i = 0; i < FieldDefine.size(); i++) {  // 遍历字段定义
		if (FieldDefine[i]->Condition & SQL_CONDITION) {  // 字段作为条件
			if (!isfirst)Where += " AND ";  // 非第一个条件前添加AND
			else isfirst = false;  // 标记为非第一个条件
			Where += (Buffer)*FieldDefine[i] + "=" + FieldDefine[i]->toSqlStr();  // 添加条件
		}
	}
	if (Where.size() > 0)  // 存在条件
		sql += " WHERE " + Where;  // 补充WHERE子句
	sql += ";";  // 补充SQL后缀
	TRACEI("sql = %s", (char*)sql);  // 输出SQL语句
	return sql;  // 返回生成的SQL语句
}

// 生成修改数据的SQL语句，根据字段修改内容和条件生成，返回SQL语句
Buffer _sqlite3_table_::Modify(const _Table_& values)
{
	//UPDATE 完整名 SET 列1=值1 , ... , 列n=值n [WHERE 条件];
	Buffer sql = "UPDATE " + (Buffer)*this + " SET ";  // 构建SQL前缀
	bool isfirst = true;  // 标记是否为第一个修改项
	for (size_t i = 0; i < values.FieldDefine.size(); i++) {  // 遍历字段定义
		if (values.FieldDefine[i]->Condition & SQL_MODIFY) {  // 字段需要修改
			if (!isfirst)sql += ",";  // 非第一个修改项前添加逗号
			else isfirst = false;  // 标记为非第一个修改项
			sql += (Buffer)*values.FieldDefine[i] + "=" + values.FieldDefine[i]->toSqlStr();  // 添加修改内容
		}
	}

	Buffer Where = "";  // 条件字符串
	for (size_t i = 0; i < values.FieldDefine.size(); i++) {  // 遍历字段定义
		if (values.FieldDefine[i]->Condition & SQL_CONDITION) {  // 字段作为条件
			if (!isfirst)Where += " AND ";  // 非第一个条件前添加AND（注：此处isfirst复用，实际应为新标记）
			else isfirst = false;  // 标记为非第一个条件
			Where += (Buffer)*values.FieldDefine[i] + "=" + values.FieldDefine[i]->toSqlStr();  // 添加条件
		}
	}
	if (Where.size() > 0)  // 存在条件
		sql += " WHERE " + Where;  // 补充WHERE子句
	sql += " ;";  // 补充SQL后缀
	TRACEI("sql = %s", (char*)sql);  // 输出SQL语句
	return sql;  // 返回生成的SQL语句
}

// 生成查询数据的SQL语句，根据条件查询所有字段，返回SQL语句
Buffer _sqlite3_table_::Query(const Buffer& condition)
{//SELECT 列1 ,列2 ,... ,列n FROM 完整名 [WHERE 条件];
	Buffer sql = "SELECT ";  // 构建SQL前缀
	for (size_t i = 0; i < FieldDefine.size(); i++)  // 遍历字段定义
	{
		if (i > 0)sql += ',';  // 字段间添加逗号分隔
		sql += '"' + FieldDefine[i]->Name + "\" ";  // 添加字段名
	}
	sql += " FROM " + (Buffer)*this + " ";  // 补充FROM子句
	if (condition.size() > 0) {  // 存在查询条件
		sql += " WHERE " + condition;  // 补充WHERE子句
	}
	sql += ";";  // 补充SQL后缀
	TRACEI("sql = %s", (char*)sql);  // 输出SQL语句
	return sql;  // 返回生成的SQL语句
}

// 复制当前表对象，返回新的表对象指针
PTable _sqlite3_table_::Copy() const
{
	return PTable(new _sqlite3_table_(*this));  // 通过拷贝构造函数创建新对象并返回
}

// 清除所有字段的使用标记（Condition）
void _sqlite3_table_::ClearFieldUsed()
{
	for (size_t i = 0; i < FieldDefine.size(); i++) {  // 遍历所有字段
		FieldDefine[i]->Condition = 0;  // 重置Condition为0
	}
}

// 重载Buffer类型转换运算符，返回带引号的表全名（数据库.表名）
_sqlite3_table_::operator const Buffer() const
{
	Buffer Head;  // 数据库名前缀
	if (Database.size())  // 数据库名非空
		Head = '"' + Database + "\".";  // 构建数据库名前缀（带引号）
	return Head + '"' + Name + '"';  // 返回完整表名（带引号）
}

// _sqlite3_field_类的默认构造函数，初始化字段类型和值
_sqlite3_field_::_sqlite3_field_()
	:_Field_() {
	nType = TYPE_NULL;  // 字段类型默认为NULL
	Value.Double = 0.0;  // 数值默认值为0.0
}

// _sqlite3_field_类的构造函数，初始化字段属性
_sqlite3_field_::_sqlite3_field_(int ntype, const Buffer& name, unsigned attr, const Buffer& type, const Buffer& size, const Buffer& default_, const Buffer& check)
{
	nType = ntype;  // 设置字段类型
	switch (ntype)  // 根据类型初始化值存储
	{
	case TYPE_VARCHAR:
	case TYPE_TEXT:
	case TYPE_BLOB:
		Value.String = new Buffer();  // 字符串类型分配Buffer
		break;
	}

	Name = name;  // 设置字段名
	Attr = attr;  // 设置字段属性
	Type = type;  // 设置字段类型字符串
	Size = size;  // 设置字段大小
	Default = default_;  // 设置默认值
	Check = check;  // 设置检查条件
}

// _sqlite3_field_类的拷贝构造函数，复制字段属性和值
_sqlite3_field_::_sqlite3_field_(const _sqlite3_field_& field)
{
	nType = field.nType;  // 复制字段类型
	switch (field.nType)  // 根据类型复制值
	{
	case TYPE_VARCHAR:
	case TYPE_TEXT:
	case TYPE_BLOB:
		Value.String = new Buffer();  // 分配新Buffer
		*Value.String = *field.Value.String;  // 复制字符串内容
		break;
	}

	Name = field.Name;  // 复制字段名
	Attr = field.Attr;  // 复制字段属性
	Type = field.Type;  // 复制字段类型字符串
	Size = field.Size;  // 复制字段大小
	Default = field.Default;  // 复制默认值
	Check = field.Check;  // 复制检查条件
}

// _sqlite3_field_类的析构函数，释放动态分配的内存
_sqlite3_field_::~_sqlite3_field_()
{
	switch (nType)  // 根据类型释放资源
	{
	case TYPE_VARCHAR:
	case TYPE_TEXT:
	case TYPE_BLOB:
		if (Value.String) {  // 字符串指针非空
			Buffer* p = Value.String;  // 临时指针
			Value.String = NULL;  // 重置指针
			delete p;  // 释放内存
		}
		break;
	}
}

// 生成创建字段的SQL语句片段，返回SQL片段
Buffer _sqlite3_field_::Create()
{	//"字段名" 类型 属性
	Buffer sql = '"' + Name + "\" " + Type + " ";  // 字段名和类型
	if (Attr & NOT_NULL) {  // 非空属性
		sql += " NOT NULL ";
	}
	if (Attr & DEFAULT) {  // 默认值属性
		sql += " DEFAULT " + Default + " ";
	}
	if (Attr & UNIQUE) {  // 唯一属性
		sql += " UNIQUE ";
	}
	if (Attr & PRIMARY_KEY) {  // 主键属性
		sql += " PRIMARY KEY ";
	}
	if (Attr & CHECK) {  // 检查条件属性
		sql += " CHECK( " + Check + ") ";
	}
	if (Attr & AUTOINCREMENT) {  // 自增属性
		sql += " AUTOINCREMENT ";
	}
	return sql;  // 返回生成的SQL片段
}

// 从字符串加载字段值，根据字段类型解析
void _sqlite3_field_::LoadFromStr(const Buffer& str)
{
	switch (nType)  // 根据类型处理
	{
	case TYPE_NULL:
		break;  // NULL类型不处理
	case TYPE_BOOL:
	case TYPE_INT:
	case TYPE_DATETIME:
		Value.Integer = atoi(str);  // 转换为整数
		break;
	case TYPE_REAL:
		Value.Double = atof(str);  // 转换为浮点数
		break;
	case TYPE_VARCHAR:
	case TYPE_TEXT:
		*Value.String = str;  // 直接赋值字符串
		break;
	case TYPE_BLOB:
		*Value.String = Str2Hex(str);  // 转换为十六进制字符串
		break;
	default:
		TRACEW("type=%d", nType);  // 未知类型警告
		break;
	}
}

// 生成字段等于值的表达式，用于条件判断，返回表达式字符串
Buffer _sqlite3_field_::toEqualExp() const
{
	Buffer sql = (Buffer)*this + " = ";  // 字段名=
	std::stringstream ss;  // 字符串流
	switch (nType)  // 根据类型处理值
	{
	case TYPE_NULL:
		sql += " NULL ";  // NULL值
		break;
	case TYPE_BOOL:
	case TYPE_INT:
	case TYPE_DATETIME:
		ss << Value.Integer;  // 整数转换为字符串
		sql += ss.str() + " ";
		break;
	case TYPE_REAL:
		ss << Value.Double;  // 浮点数转换为字符串
		sql += ss.str() + " ";
		break;
	case TYPE_VARCHAR:
	case TYPE_TEXT:
	case TYPE_BLOB:
		sql += '"' + *Value.String + "\" ";  // 字符串带引号
		break;
	default:
		TRACEW("type=%d", nType);  // 未知类型警告
		break;
	}
	return sql;  // 返回表达式
}

// 将字段值转换为SQL语句中可用的字符串形式，返回值字符串
Buffer _sqlite3_field_::toSqlStr() const
{
	Buffer sql = "";  // 结果字符串
	std::stringstream ss;  // 字符串流
	switch (nType)  // 根据类型处理值
	{
	case TYPE_NULL:
		sql += " NULL ";  // NULL值
		break;
	case TYPE_BOOL:
	case TYPE_INT:
	case TYPE_DATETIME:
		ss << Value.Integer;  // 整数转换为字符串
		sql += ss.str() + " ";
		break;
	case TYPE_REAL:
		ss << Value.Double;  // 浮点数转换为字符串
		sql += ss.str() + " ";
		break;
	case TYPE_VARCHAR:
	case TYPE_TEXT:
	case TYPE_BLOB:
		sql += '"' + *Value.String + "\" ";  // 字符串带引号
		break;
	default:
		TRACEW("type=%d", nType);  // 未知类型警告
		break;
	}
	return sql;  // 返回值字符串
}

// 重载Buffer类型转换运算符，返回带引号的字段名
_sqlite3_field_::operator const Buffer() const
{
	return '"' + Name + '"';  // 带引号的字段名
}

// 将字符串转换为十六进制表示，返回十六进制字符串
Buffer _sqlite3_field_::Str2Hex(const Buffer& data) const
{
	const char* hex = "0123456789ABCDEF";  // 十六进制字符表
	std::stringstream ss;  // 字符串流
	for (auto ch : data)  // 遍历每个字符
		ss << hex[(unsigned char)ch >> 4] << hex[(unsigned char)ch & 0xF];  // 转换为两位十六进制
	return ss.str();  // 返回十六进制字符串
}