#pragma once

#include <string>
#include <vector>
#include <optional>

#include "core/Attachment.h"
#include "storage/IAttachmentStorage.h"
#include "storage/AttachmentFileStore.h"

/**
* @brief 附件的业务编排层： 把元数据存储和文件存储串起来，处理跨层一致性
 */
class AttachmentManager{
public:
    /**
    * @brief 构造管理器
    * @param metadata 附件元数据存储
    * @param files 附件文件存储
     */
    AttachmentManager(IAttachmentStorage& metadata, AttachmentFileStore& files);

    /**
    * @brief 给任务挂一个附件：先插入元数据拿 id，再复制文件
    * @param taskId 所属任务 id
    * @param sourcePath 源文件路径
    * @return 新附件 id
    * @throws std::runtime_error 当任务不存在或者复制失败时
     */
    int attach(int taskId, const std::string& sourcePath);

    /**
    * @brief 解除一个附件：删元数据 + 删物理文件
    * @param id 附件 id
    * @return true 元数据删除成功；false 未找到该 id
     */
    bool detach(int id);

    /**
    * @brief 按 id 查找一条附件元数据（转调元数据存储）
    * @param id 附件 id
    * @return 找到则返回该附件；未找到返回 std::nullopt
    */
    std::optional<Attachment> getAttachment(int id);

    /**
    * @brief 取回一个附件：按 id 找到元数据，把存储的文件复制到目标目录并还原原始文件名
    * @param id 附件 id
    * @param destDir 目标目录（不存在会自动创建）
    * @param overwrite 目标文件已存在时是否覆盖
    * @return true 找到并取回成功；false 未找到该 id
    * @throws std::runtime_error 当复制文件失败时
     */
    bool retrieve(int id, const std::string& destDir, bool overwrite = false);

    /**
    * @brief 列出某任务的所有附件（转调元数据存储）
    * @param taskId 任务 id
    * @return 该任务的附件列表；没有附件时返回空列表
    */
    std::vector<Attachment> listAttachments(int taskId);
private:
    IAttachmentStorage& metadata_;  ///< 附件元数据存储
    AttachmentFileStore& files_;    ///< 附件文件存储
};
