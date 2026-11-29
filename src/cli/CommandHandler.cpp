#include "cli/CommandHandler.h"
#include "utils/Logger.h"
#include <iostream>
#include <stdexcept>
#include <string>
#include <cstdlib>
#include <memory>
#include <filesystem>

#include "core/TodoManager.h"
#include "core/AttachmentManager.h"
#include "storage/AttachmentFileStore.h"
#include "storage/SQLiteAttachmentStorage.h"
#include "storage/IStorage.h"
#include "storage/SQLiteStorage.h"
#include "storage/Storage.h"

namespace fs = std::filesystem;

void CommandHandler::handle(int argc, char* argv[]){
    if (argc < 2){
        // std::cout << "Usage: ./toda <command>" << std::endl;
        Logger::error("Usage: ./todo <command>");
        return;
    }
    
    std::string command = argv[1];

    // 附件命令：走附件栈
    if (command == "attach" || command == "attachments" || command == "get" || command == "detach"){
        handleAttachmentCommand(command, argc, argv);
        return;
    }

    std::string storageType = "sqlite";     /// 两种模式：json 或者 sqlite
    if (const char* envType = std::getenv("TODO_STORAGE")){
        storageType = envType;
    }

    std::unique_ptr<IStorage> storage;

    if (storageType == "sqlite"){
        std::string dbPath = "data/tasks.db";
        if (const char* envDb = std::getenv("TODO_DB_FILE")){
            dbPath = envDb;
        }
        storage = std::make_unique<SQLiteStorage>(dbPath);
    }
    else{
        std::string filePath = "data/tasks.json";
        if (const char* envFile = std::getenv("TODO_DATA_FILE")){
            filePath = envFile;
        }
        storage = std::make_unique<Storage>(filePath);
    }

    TodoManager manager(*storage);
    

    if (command == "add"){
        if (argc < 3){
            // std::cout << "Please provide a task." << std::endl;
            Logger::error("Please povide a task.");
            return;
        }

        std::string task = argv[2];

        manager.addTodo(task);

        // std::cout << "Task added." << std::endl;
        Logger::info("Task added.");
    }
    else if (command == "list"){
        manager.listTodos();
    }
    else if (command == "done"){
        if (argc < 3){
            // std::cout << "Please provide task id." << std::endl;
            Logger::error("Please provide task id.");
            return;
        }
        int id = 0;
        try{
            id = std::stoi(argv[2]);
        }
        catch (const std::invalid_argument&){
            Logger::error("Task id must be a number");
            return;
        }
        catch (const std::out_of_range&){
            Logger::error("Task id is too large");
            return;
        }
        if (manager.markDone(id)){
            Logger::info("Task marked as done");
        }
        else{
            Logger::error("Task not found");
            return;
        }   
    }
    else if(command == "delete"){
        if (argc < 3){
            Logger::error("Please provide task id.");
            return;
        }

        int id = 0;
        try{
            id = std::stoi(argv[2]);
        }
        catch (const std::invalid_argument&){
            Logger::error("Task id must be a number");
            return;
        }
        catch (const std::out_of_range&){
            Logger::error("Task id is too large");
            return;
        }

        if (manager.deleteTodo(id)){
            Logger::info("Task id deleted");
        }
        else{
            Logger::error("Task not found");
            return;
        }
    }
    else if(command == "search"){
        if (argc < 3){
            Logger::error("Please provide task text.");
            return;
        }

        const std::string& task_text = argv[2];
        
        std::vector<Todo> result = manager.searchTodos(task_text);

        manager.printTodos(result);

        Logger::info("Search successful.");
    }
    else if (command == "edit"){
        if (argc < 4){
            Logger::error("Please provide task id and text.");
            return;
        }

        int id = 0;
        try{
            id = std::stoi(argv[2]);
        }
        catch (const std::invalid_argument&){
            Logger::error("Task id must be a number");
            return;
        }
        catch (const std::out_of_range&){
            Logger::error("Task id is too large");
            return;
        }

        if (manager.editTodo(id, argv[3])){
            Logger::info("successed edit.");
        }
        else{
            Logger::info("Please provide right id and text");
        }

        manager.listTodos();
    }
    else{
        Logger::error("Unknow command.");
    }
}


void CommandHandler::handleAttachmentCommand(const std::string& command, int argc, char* argv[]){
    // 附件只支持 SQLite后端
    std::string storageType = "sqlite";  /// 两种模式：json 或者 sqlite
    if (const char* envType = std::getenv("TODO_STORAGE")){
        storageType = envType;
    }
    if (storageType != "sqlite"){
        Logger::error("Attachments require the SQLite backend. Run with TODO_STORAGE=sqlite.");
        return;
    }

    std::string dbPath = "data/tasks.db";
    if (const char* envDb = std::getenv("TODO_DB_FILE")){
        dbPath = envDb;
    }
    std::string attachDir = "data/attachments";
    if (const char* envDir = std::getenv("TODO_ATTACHMENTS_DIR")){
        attachDir = envDir;
    }

    SQLiteAttachmentStorage metadata(dbPath);
    AttachmentFileStore files(attachDir);
    AttachmentManager manager(metadata, files);

    if (command == "attach"){
        if (argc < 4){
            Logger::error("Usage: todo attach <taskId> <file>");
            return;
        }
        int taskId = 0;
        try{
            taskId = std::stoi(argv[2]);
        }
        catch(const std::invalid_argument&){
            Logger::error("Task id must be a number");
            return;
        }
        catch(const std::out_of_range&){
            Logger::error("Task id is too large");
            return;
        }

        std::string sourcePath = argv[3];
        std::string originalName = fs::path(sourcePath).filename().string();

        bool duplicate = false;
        Attachment duplicate_att(0, 0, "");
        for (const auto& att: manager.listAttachments(taskId)){
            if (att.originalName == originalName){
                duplicate = true;
                duplicate_att = att;
                break;
            }
        }

        while (duplicate){
            std::cout << "Attachment " << originalName << " already exists. Overwrite? [y/N] ";
            std::string answer;
            std::getline(std::cin, answer);
            if (answer == "n" || answer == "N"){
                Logger::info("Skipped.");
                return;
            }
            else if (answer == "y" || answer == "Y"){
                manager.detach(duplicate_att.id);
                break;
            }
        }
        
        int id = manager.attach(taskId, argv[3]);
        Logger::info("Attachment added with id " + std::to_string(id));
    }
    else if (command == "attachments"){
        if (argc < 3){
            Logger::error("Usage: todo attachments <taskId>");
            return;
        }
        int taskId = 0;
        try{
            taskId = std::stoi(argv[2]);
        }
        catch(const std::invalid_argument&){
            Logger::error("Task id must be a number");
            return;
        }
        catch(const std::out_of_range&){
            Logger::error("Task id is too large");
            return;
        }

        auto list = manager.listAttachments(taskId);
        if (list.empty()){
            std::cout << "No attachments." << std::endl;
        }
        else{
            for (const auto& att : list){
                std::cout << att.id << ". " << att.originalName << std::endl;
            }
        }
    }
    else if (command == "get"){
        if (argc < 3){
            Logger::error("Usage: todo get <attachmentId> [destDir]");
            return;
        }
        int id = 0;
        try{
            id = std::stoi(argv[2]);
        }
        catch(const std::invalid_argument&){
            Logger::error("Attachment id must be a number");
            return;
        }
        catch(const std::out_of_range&){
            Logger::error("Attachment id is too large");
            return;
        }

        std::string destDir = ".";
        if (argc >= 4){
            destDir = argv[3];
        }

        auto att =manager.getAttachment(id);

        if (!att){
            Logger::error("Attachment not found");
            return;
        }

        std::string destPath = destDir + "/" + att->originalName;
        bool overwrite = false;
        
        bool duplicate = fs::exists(destPath);
        while (duplicate){
            std::cout << "File " << destPath << " already exists. Overwrite? [y/N] ";
            std::string answer;
            std::getline(std::cin, answer);
            if (answer == "n" || answer == "N"){
                Logger::info("Skipped.");
                return;
            }
            else if (answer == "y" || answer == "Y"){
                overwrite = true;
                break;
            }
        }

        manager.retrieve(id, destDir, overwrite);
        Logger::info("Attachment retrieved to " + destDir);
    }
    else if (command == "detach"){
        if (argc < 3){
            Logger::error("Usage: todo detach <attachmentId>");
            return;
        }
        int id = 0;
        try{
            id = std::stoi(argv[2]);
        }
        catch(const std::invalid_argument&){
            Logger::error("Attachment id must be a number");
            return;
        }
        catch(const std::out_of_range&){
            Logger::error("Attachment id is too large");
            return;
        }

        if (manager.detach(id)){
            Logger::info("Attachment detached");
        }
        else{
            Logger::error("Attachment not found");
        }
    }
}