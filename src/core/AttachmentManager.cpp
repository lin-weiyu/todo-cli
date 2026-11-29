#include "core/AttachmentManager.h"
#include "storage/AttachmentFileStore.h"
#include "storage/IAttachmentStorage.h"

#include <filesystem>
#include <string>

namespace fs = std::filesystem;

AttachmentManager::AttachmentManager(IAttachmentStorage& metadata, AttachmentFileStore& files) 
    : metadata_(metadata), files_(files){}

int AttachmentManager::attach(int taskId, const std::string& sourcePath){
    std::string originalName = fs::path(sourcePath).filename().string();

    int id = metadata_.addAttachment(taskId, originalName);

    try{
        files_.store(id, sourcePath);
    }
    catch(...){
        metadata_.removeAttachment(id);
        throw;
    }

    return id;
}

bool AttachmentManager::detach(int id){
    bool removed = metadata_.removeAttachment(id);
    files_.remove(id);
    return removed;
}

bool AttachmentManager::retrieve(int id, const std::string& destDir, bool overwrite){
    auto att = metadata_.getAttachment(id);
    if (!att){
        return false;
    }

    fs::create_directories(destDir);

    if (overwrite){
        fs::copy_file(files_.path(id), destDir + "/" + att->originalName, fs::copy_options::overwrite_existing);
    }
    else{
        fs::copy_file(files_.path(id), destDir + "/" + att->originalName);
    }

    return true;
}

std::vector<Attachment> AttachmentManager::listAttachments(int taskId){
    return metadata_.listAttachments(taskId);
}

std::optional<Attachment> AttachmentManager::getAttachment(int id){
    return metadata_.getAttachment(id);
}