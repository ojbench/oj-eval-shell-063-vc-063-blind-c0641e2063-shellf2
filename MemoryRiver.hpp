#ifndef BPT_MEMORYRIVER_HPP
#define BPT_MEMORYRIVER_HPP

#include <fstream>
#include <string>

using std::string;
using std::fstream;
using std::ifstream;
using std::ofstream;

template<class T, int info_len = 2>
class MemoryRiver {
private:
    // User info occupies [0, info_len). We keep one extra hidden int for the free-list head.
    static constexpr int hidden_info_base = info_len;

    fstream file;
    string file_name;
    int sizeofT = sizeof(T);

    void open_file() {
        file.open(file_name, std::ios::in | std::ios::out | std::ios::binary);
    }

    void close_file() {
        if (file.is_open()) file.close();
    }

    int read_hidden_info() {
        int tmp = 0;
        file.seekg(static_cast<std::streamoff>(hidden_info_base) * sizeof(int), std::ios::beg);
        file.read(reinterpret_cast<char *>(&tmp), sizeof(int));
        if (!file) {
            file.clear();
            tmp = 0;
        }
        return tmp;
    }

    void write_hidden_info(int value) {
        file.seekp(static_cast<std::streamoff>(hidden_info_base) * sizeof(int), std::ios::beg);
        file.write(reinterpret_cast<char *>(&value), sizeof(int));
    }

public:
    MemoryRiver() = default;

    MemoryRiver(const string& file_name) : file_name(file_name) {}

    void initialise(string FN = "") {
        if (FN != "") file_name = FN;
        file.open(file_name, std::ios::out | std::ios::binary | std::ios::trunc);
        int tmp = 0;
        for (int i = 0; i < info_len; ++i)
            file.write(reinterpret_cast<char *>(&tmp), sizeof(int));
        // Reserve one extra hidden int for the free-list head.
        file.write(reinterpret_cast<char *>(&tmp), sizeof(int));
        file.close();
    }


	//读出第n个int的值赋给tmp，1_base
    void get_info(int &tmp, int n) {
        if (n > info_len || n <= 0) return;
        open_file();
        file.seekg(static_cast<std::streamoff>(n - 1) * sizeof(int), std::ios::beg);
        file.read(reinterpret_cast<char *>(&tmp), sizeof(int));
        close_file();
    }


	//将tmp写入第n个int的位置，1_base
    void write_info(int tmp, int n) {
        if (n > info_len || n <= 0) return;
        open_file();
        file.seekp(static_cast<std::streamoff>(n - 1) * sizeof(int), std::ios::beg);
        file.write(reinterpret_cast<char *>(&tmp), sizeof(int));
        close_file();
    }
    

	//在文件合适位置写入类对象t，并返回写入的位置索引index
    //位置索引意味着当输入正确的位置索引index，在以下三个函数中都能顺利的找到目标对象进行操作
    //位置索引index可以取为对象写入的起始位置
    int write(T &t) {
        open_file();
        int free_head = read_hidden_info();
        int index = 0;

        if (free_head != 0) {
            // Reuse a deleted slot from the free list.
            index = free_head;
            int next_free = 0;
            file.seekg(index, std::ios::beg);
            file.read(reinterpret_cast<char *>(&next_free), sizeof(int));
            write_hidden_info(next_free);
        } else {
            file.seekp(0, std::ios::end);
            index = static_cast<int>(file.tellp());
        }

        file.seekp(index, std::ios::beg);
        file.write(reinterpret_cast<char *>(&t), sizeof(T));
        close_file();
        return index;
    }
    

    //用t的值更新位置索引index对应的对象，保证调用的index都是由write函数产生
    void update(T &t, const int index) {
        open_file();
        file.seekp(index, std::ios::beg);
        file.write(reinterpret_cast<char *>(&t), sizeof(T));
        close_file();
    }

	
    //读出位置索引index对应的T对象的值并赋值给t，保证调用的index都是由write函数产生
    void read(T &t, const int index) {
        open_file();
        file.seekg(index, std::ios::beg);
        file.read(reinterpret_cast<char *>(&t), sizeof(T));
        close_file();
    }

	
    //删除位置索引index对应的对象(不涉及空间回收时，可忽略此函数)，保证调用的index都是由write函数产生
    void Delete(int index) {
        open_file();
        int free_head = read_hidden_info();
        file.seekp(index, std::ios::beg);
        file.write(reinterpret_cast<char *>(&free_head), sizeof(int));
        write_hidden_info(index);
        close_file();
    }
};


#endif //BPT_MEMORYRIVER_HPP
