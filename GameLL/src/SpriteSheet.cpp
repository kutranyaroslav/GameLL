#include "SpriteSheet.h"
#include "Anim_Directional.h"
#include "Anim_DirectionRows.h"
#include <filesystem>
#include <iterator>

SpriteSheet::SpriteSheet(TextureManager *i_textureManager) : m_textureManager(i_textureManager),
                                                             m_animationCurrent(nullptr),
                                                             m_spriteScale(1.0f, 1.0f), m_direction(Direction::Right) {
}

SpriteSheet::~SpriteSheet() { ReleaseSheet(); }

bool SpriteSheet::LoadSheet(const std::string &i_file, const EntityState *previewPose) {
    std::ifstream sheet;
    sheet.open(Utils::GetWorkingDirectory() + i_file);
    if (sheet.is_open()) {
        ReleaseSheet();
        m_sourceFile = i_file;
        m_localDoorPosts = {};
        m_rowShifts.clear();
        m_declaresRowShifts = false;
        static std::unordered_map<std::string, std::weak_ptr<CrouchBoxes> > profiles;
        auto &cached = profiles[i_file];
        m_boxes = cached.lock();
        if (!m_boxes) {
            m_boxes = std::make_shared<CrouchBoxes>();
            cached = m_boxes;
        }
        CrouchBoxes loaded{};
        std::string line;
        while (std::getline(sheet, line)) {
            if (line[0] == '|') { continue; }
            std::stringstream keystream(line);
            std::string tag;
            if (keystream >> tag && tag == "CrouchBounds") {
                int dir;
                sf::IntRect rect;
                if (keystream >> dir >> rect.left >> rect.top >> rect.width >> rect.height &&
                    dir >= 0 && dir < 8 && rect.left >= 0 && rect.top >= 0 && rect.width > 0 && rect.height > 0) {
                    loaded[dir] = rect;
                }
                continue;
            }
            if (tag == "RowShift") {
                std::string clip;
                int rows = 0;
                if (keystream >> clip >> rows) {
                    m_rowShifts[clip] = ((rows % 8) + 8) % 8;
                    m_declaresRowShifts = true;
                }
                continue;
            }
            if (tag == "OpenDoorPosts") {
                std::array<sf::FloatRect, 2> posts{};
                bool valid = true;
                for (auto &post: posts) {
                    if (!(keystream >> post.left >> post.top >> post.width >> post.height) ||
                        post.width <= 0 || post.height <= 0) {
                        valid = false;
                        break;
                    }
                }
                if (valid) { m_localDoorPosts = posts; }
                continue;
            }
            keystream.clear();
            keystream.seekg(0);
            int type;
            if (!(keystream >> type)) { continue; }
            SheetProperties property;
            property = static_cast<SheetProperties>(type);
            switch (property) {
                case SheetProperties::EntityEvents: {
                    EntityState event;
                    int tempEvent;
                    if (!(keystream >> tempEvent)) { continue; }
                    event = static_cast<EntityState>(tempEvent);
                    std::string animation;
                    if (!(keystream >> animation)) { continue; }
                    if (previewPose && (event != *previewPose || m_actionsToAnimations.count(event))) { continue; }
                    if (!m_textureManager->RequireResource(animation)) {
                        continue;
                    }
                    m_actionsToAnimations[event].push_back(animation);
                    break;
                }
                case SheetProperties::Texture: {
                    if (m_texture != "") {
                        std::cerr << "Duplicate texture entries in: " << i_file << "\n";
                        continue;
                    }
                    std::string texture;
                    keystream >> texture;
                    if (!m_textureManager->RequireResource(texture)) {
                        std::cerr << "Could not set up the texture: " << texture << "\n";
                        continue;
                    }
                    m_texture = texture;
                    m_original = m_textureManager->GetResource(texture);
                    m_sprite.setTexture(*m_original);
                    m_atlas = m_textureManager->AtlasFor(texture, m_atlasOffset);
                    break;
                }
                case SheetProperties::Size: {
                    keystream >> m_spriteSize.x >> m_spriteSize.y;
                    SetSpriteSize(m_spriteSize);
                    break;
                }
                case SheetProperties::Scale: {
                    keystream >> m_spriteScale.x >> m_spriteScale.y;
                    m_sprite.setScale(m_spriteScale);
                    break;
                }
                case SheetProperties::AnimationType: {
                    keystream >> m_animType;
                    break;
                }
                case SheetProperties::Animations: {
                    std::string name;
                    keystream >> name;
                    if (m_animations.find(name) != m_animations.end()) {
                        std::cerr << "Duplicate Animation " << name << "\n";
                        continue;
                    }
                    Anim_Base *anim = nullptr;
                    if (m_animType == "Directional") {
                        anim = new Anim_Directional();
                    } else if (m_animType == "DirectionRows") {
                        anim = new Anim_DirectionRows();
                    } else {
                        //to be expanded
                        std::cerr << "unknown type of animations " << "\n ";
                        continue;
                    }
                    if (!(keystream >> *anim)) {
                        std::cerr << "Invalid animation timing or fields for " << name << '\n';
                        delete anim;
                        continue;
                    }
                    anim->SetSpriteSheet(this);
                    anim->SetName(name);
                    anim->Reset();
                    m_animations.emplace(name, anim);
                    if (m_animationCurrent) { continue; }
                    m_animationCurrent = anim;
                    m_animationCurrent->Play();
                    break;
                }
                case SheetProperties::RenderPart: {
                    SpritePart part;
                    if (!(keystream >> part.rectangle.left >>
                          part.rectangle.top >> part.rectangle.width >>
                          part.rectangle.height >> part.layerOffset)) {
                        std::cerr << "Invalid RenderPart in " << i_file << '\n';
                        continue;
                    }
                    const sf::IntRect &rect = part.rectangle;

                    // Size must appear before RenderPart in the sheet file.
                    if (rect.left < 0 || rect.top < 0 ||
                        rect.width <= 0 || rect.height <= 0 ||
                        rect.width > m_spriteSize.x ||
                        rect.height > m_spriteSize.y ||
                        rect.left > m_spriteSize.x - rect.width ||
                        rect.top > m_spriteSize.y - rect.height) {
                        std::cerr << "RenderPart outside frame in "
                                << i_file << '\n';
                        continue;
                    }

                    m_parts.push_back(part);
                    break;
                }
                default:
                    break;
            }
        }
        sheet.close();
        *m_boxes = loaded;

        const EntityState initial = previewPose ? *previewPose : EntityState::Idle;
        // SetAnimation returns false for a no-op as well as a missing clip.
        // Old single-texture sheets already started the first clip while parsing.
        const std::string first = initial == EntityState::Idle_Crouch ? "Idle_Crouch" : "Idle";
        const bool bound = m_actionsToAnimations.empty() && m_animationCurrent &&
                           m_animationCurrent->GetName() == first && m_sprite.getTexture();
        if (m_animType == "DirectionRows" && !bound &&
            !SetStateAnimation(initial, first, true, true)) {
            std::cerr << "Could not bind the idle texture in " << i_file << '\n';
            return false;
        }
        if (previewPose && m_animationCurrent) { m_animationCurrent->Reset(); }
        return true;
    }
    std::cerr << "Failed oppening the file " << i_file << "\n";
    return false;
}

bool SpriteSheet::GenerateCrouchBoxes(CrouchBoxes &boxes, std::array<bool, 8> &detected) {
    if (m_animType != "DirectionRows" || !m_animationCurrent || m_animationCurrent->GetName() != "Idle_Crouch" ||
        !m_sprite.getTexture() || m_spriteSize.x <= 0 || m_spriteSize.y <= 0) { return false; }
    const auto image = m_sprite.getTexture()->copyToImage();
    const auto size = image.getSize();
    const auto first = m_animationCurrent->m_startFrame, last = m_animationCurrent->m_endFrameEast;
    if (first > last || last >= size.x / m_spriteSize.x || size.y / m_spriteSize.y < 8) { return false; }
    boxes = *m_boxes;
    for (int d = 0; d < 8; ++d) {
        SetSpriteDir(static_cast<Direction>(d));
        const int row = m_sprite.getTextureRect().top;
        std::array<std::vector<int>, 4> edges;
        for (unsigned frame = first; frame <= last; ++frame) {
            int left = m_spriteSize.x, top = m_spriteSize.y, right = 0, bottom = 0;
            for (int y = 0; y < m_spriteSize.y; ++y) {
                const auto *pixels = image.getPixelsPtr() + 4ull * ((row + y) * size.x + frame * m_spriteSize.x);
                for (int x = 0; x < m_spriteSize.x; ++x) {
                    if (pixels[4 * x + 3] < 220) { continue; }
                    left = std::min(left, x);
                    right = std::max(right, x + 1);
                    top = std::min(top, y);
                    bottom = std::max(bottom, y + 1);
                }
            }
            if (right > left) {
                edges[0].push_back(left);
                edges[1].push_back(top);
                edges[2].push_back(right);
                edges[3].push_back(bottom);
            }
        }
        detected[d] = !edges[0].empty();
        if (!detected[d]) { continue; }
        int med[4];
        for (int i = 0; i < 4; ++i) {
            auto &e = edges[i];
            std::sort(e.begin(), e.end());
            med[i] = (e[(e.size() - 1) / 2] + e[e.size() / 2]) / 2;
        }
        boxes[d] = {med[0], med[1], med[2] - med[0], med[3] - med[1]};
    }
    SetSpriteDir(Direction::Right);
    return true;
}

bool SpriteSheet::SaveCrouchBoxes(const CrouchBoxes &boxes) {
    const std::filesystem::path path(Utils::GetWorkingDirectory() + m_sourceFile);
    std::ifstream input(path, std::ios::binary);
    if (!input) { return false; }
    std::string original{std::istreambuf_iterator<char>(input), {}};
    if (input.bad() || original.empty()) { return false; }
    input.close();
    const char *newline = original.find("\r\n") == std::string::npos ? "\n" : "\r\n";
    std::istringstream lines(original);
    std::string content, line;
    while (std::getline(lines, line)) {
        std::istringstream tokens(line);
        std::string tag;
        if (tokens >> tag && tag == "CrouchBounds") { continue; }
        content += line;
        if (!lines.eof()) { content += '\n'; }
    }
    if (!content.empty() && content.back() != '\n') { content += newline; }
    std::ostringstream output;
    output << content;
    for (int d = 0; d < 8; ++d) {
        const auto &r = boxes[d];
        if (r.width > 0 && r.height > 0) {
            output << "CrouchBounds " << d << ' ' << r.left << ' ' << r.top << ' ' << r.width << ' ' << r.height <<
                    newline;
        }
    }
    const auto temporary = path.string() + ".saving";
    std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
    if (!file) { return false; }
    file << output.str();
    file.close();
    std::error_code error;
    if (file) { std::filesystem::rename(temporary, path, error); }
    if (!file || error) {
        std::filesystem::remove(temporary, error);
        return false;
    }
    *m_boxes = boxes;
    return true;
}

std::array<sf::FloatRect, 2> SpriteSheet::OpenDoorPosts(sf::Vector2f worldPosition) const {
    sf::Transformable pose = m_sprite;
    pose.setPosition(worldPosition);
    auto posts = m_localDoorPosts;
    for (auto &rect: posts) { rect = pose.getTransform().transformRect(rect); }
    return posts;
}

void SpriteSheet::ReleaseSheet() {
    m_sprite = sf::Sprite{};
    m_parts.clear();
    for (const auto &mapping: m_actionsToAnimations) {
        for (const auto &texture: mapping.second) { m_textureManager->ReleaseResource(texture); }
    }
    m_actionsToAnimations.clear();
    if (m_texture != "") {
        m_textureManager->ReleaseResource(m_texture);
        m_texture.clear();
    }
    m_original = m_atlas = nullptr;
    m_animationCurrent = nullptr;
    while (m_animations.begin() != m_animations.end()) {
        delete m_animations.begin()->second;
        m_animations.erase(m_animations.begin());
    }
}

void SpriteSheet::SetSpriteSize(const sf::Vector2i &i_size) {
    m_spriteSize = i_size;

    m_sprite.setOrigin(m_spriteSize.x / 2, m_spriteSize.y / 2);
}

int SpriteSheet::GetRowShift(const std::string &i_clip) const {
    if (!m_declaresRowShifts) { return i_clip == "Targeting_Run" ? 2 : 0; }
    const auto found = m_rowShifts.find(i_clip);
    return found == m_rowShifts.end() ? 0 : found->second;
}

sf::Vector2i SpriteSheet::GetSpriteSize() {
    return m_spriteSize;
}

void SpriteSheet::SetSpritePos(const sf::Vector2f &i_pos) {
    m_sprite.setPosition(i_pos);
}

void SpriteSheet::SetSpriteDir(const Direction &i_dir) {
    if (m_direction == i_dir) { return; }

    m_direction = i_dir;

    if (m_animationCurrent) {
        m_animationCurrent->CropSprite();
    }
}

Direction SpriteSheet::GetSpriteDir() {
    return m_direction;
}

void SpriteSheet::CropSprite(const sf::IntRect &i_rect) {
    m_sprite.setTextureRect(i_rect);
}

bool SpriteSheet::SetAnimation(const std::string &name, const bool &play, const bool &loop,
                               const std::string &textureId) {
    const auto clip = m_animations.find(name);
    if (clip == m_animations.end()) { return false; }

    const std::string &id = textureId.empty() ? m_texture : textureId;
    sf::Texture *texture = m_textureManager->GetResource(id);
    if (!texture) { return false; }

    if (m_animationCurrent == clip->second &&
        m_sprite.getTexture() == texture && (!play || m_animationCurrent->IsPlaying())) {
        return false;
    }

    if (m_animationCurrent) {
        m_animationCurrent->Stop();
    }

    m_sprite.setTexture(*texture);
    m_animationCurrent = clip->second;
    GAMELL_PROFILE_COUNT(clipRestarts, 1);
    m_animationCurrent->SetLooping(loop);
    m_animationCurrent->Reset(); // Applies frame zero to the new texture.
    if (play) { m_animationCurrent->Play(); }
    return true;
}

bool SpriteSheet::SetStateAnimation(EntityState state, const std::string &clip,
                                    bool play, bool loop, std::size_t variant) {
    // Older sheets use one default texture for all clips.
    if (m_actionsToAnimations.empty()) {
        return SetAnimation(clip, play, loop);
    }
    const auto entry = m_actionsToAnimations.find(state);
    if (entry == m_actionsToAnimations.end() ||
        variant >= entry->second.size()) {
        return false;
    }
    return SetAnimation(clip, play, loop, entry->second[variant]);
}

void SpriteSheet::Update(const sf::Time &i_dT) {
    if (m_animationCurrent) {
        m_animationCurrent->Update(i_dT);
    }
}

void SpriteSheet::Draw(sf::RenderTarget *i_wind) {
    i_wind->draw(m_sprite);
}

void SpriteSheet::DrawOnLayer(sf::RenderTarget &i_wind,
                              unsigned int i_entityLayer, unsigned int i_drawingLayer, bool useParts) {
    if (!useParts || m_parts.empty()) {
        if (i_entityLayer == i_drawingLayer) { i_wind.draw(m_sprite); }
        return;
    }
    std::vector<sf::Vertex> vertices;
    AppendLayer(vertices, i_entityLayer, i_drawingLayer, true);
    if (!vertices.empty()) {
        i_wind.draw(vertices.data(), vertices.size(), sf::Triangles, sf::RenderStates(m_sprite.getTexture()));
    }
}

const sf::Texture *SpriteSheet::PackedTexture(sf::Vector2f &offset) const {
    if (!m_atlas || m_sprite.getTexture() != m_original || m_original->isSmooth() ||
        m_original->isRepeated()) { return nullptr; }
    const auto r = m_sprite.getTextureRect();
    const auto s = m_original->getSize();
    if (r.left < 0 || r.top < 0 || r.width <= 0 || r.height <= 0 ||
        r.left+r.width > int(s.x) || r.top+r.height > int(s.y)) { return nullptr; }
    offset = m_atlasOffset;
    return m_atlas;
}

void SpriteSheet::AppendLayer(std::vector<sf::Vertex> &out, unsigned base, unsigned layer, bool parts,
                              sf::Vector2f offset) const {
    auto frame = m_sprite.getTextureRect();
    frame.left += int(offset.x);
    frame.top += int(offset.y);
    const auto &transform = m_sprite.getTransform();
    const auto color = m_sprite.getColor();
    auto append = [&](sf::IntRect region) {
        const auto corner = [&](int dx, int dy) {
            return sf::Vertex(transform.transformPoint(float(region.left+std::abs(dx)), float(region.top+std::abs(dy))),
                color, {float(frame.left+region.left+dx), float(frame.top+region.top+dy)});
        };
        const auto a=corner(0,0), b=corner(0,region.height), c=corner(region.width,0), d=corner(region.width,region.height);
        out.insert(out.end(), {a,b,c,c,b,d});
    };
    if (!parts || m_parts.empty()) {
        if (base == layer) { append({0,0,frame.width,frame.height}); }
    } else {
        for (const auto &part : m_parts) {
            if (static_cast<long long>(base)+part.layerOffset == layer) { append(part.rectangle); }
        }
    }
}

Anim_Base *SpriteSheet::GetCurrentAnim() {
    return m_animationCurrent;
}

sf::Sprite *SpriteSheet::GetSprite() { return &m_sprite; }
