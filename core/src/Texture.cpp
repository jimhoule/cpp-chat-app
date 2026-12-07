#include "Texture.h"

#include <GLAD/glad.h>
#define STB_IMAGE_IMPLEMENTATION
#include <stb/stb_image.h>

// ***********
// * GETTERS *
// ***********
unsigned int Texture::GetId() const
{
	return m_id;
}

unsigned int Texture::GetUnit() const
{
	return m_unit;
}

// **********
// * PUBLIC *
// **********
Texture::LoadResult Texture::Load(const std::string &filePath, const unsigned int unit)
{
	m_unit = unit;

	int width = 0;
	int height = 0;
	int channelsCount = 0;

	/**
	 * NOTES:
	 * 	- Handles image load failure error
	 * 	- File missing or not a readable image
	 */
	unsigned char *imageRawData = stbi_load(filePath.c_str(), &width, &height, &channelsCount, 0);
	if (!imageRawData)
	{
		return LoadResult::FILE_NOT_READABLE;
	}

	// Determines the format based on the number of channels
	GLenum format = 0;
	if (channelsCount == 1)
		format = GL_RED;
	else if (channelsCount == 3)
		format = GL_RGB;
	else if (channelsCount == 4)
		format = GL_RGBA;
	else
	{
		/**
		 * NOTES:
		 * 	- Handles unsupported format error
		 * 	- Checked before any GL call so a failed load creates no texture
		 */
		stbi_image_free(imageRawData);
		return LoadResult::UNSUPPORTED_CHANNEL_COUNT;
	}

	glGenTextures(1, &m_id);
	Bind();

	// Sets texture wrapping and filtering options
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	// Uploads the image data to the GPU
	glTexImage2D(
		GL_TEXTURE_2D,
		0,
		static_cast<GLint>(format),
		width,
		height,
		0,
		static_cast<GLint>(format),
		GL_UNSIGNED_BYTE,
		imageRawData
	);
	// Generates mipmaps
	glGenerateMipmap(GL_TEXTURE_2D);

	// Frees the image data from CPU memory
	stbi_image_free(imageRawData);
	Unbind();

	return LoadResult::OK;
}

void Texture::Destroy() const
{
	if (m_id == 0)
		return;
	glDeleteTextures(1, &m_id);
}

void Texture::Bind() const
{
	glActiveTexture(GL_TEXTURE0 + m_unit);
	glBindTexture(GL_TEXTURE_2D, m_id);
}

void Texture::Unbind() const
{
	glBindTexture(GL_TEXTURE_2D, 0);
}

std::string Texture::ConvertLoadResultToString(LoadResult loadResult) const
{
	switch (loadResult)
	{
		case LoadResult::OK:
			return "OK";

		case LoadResult::FILE_NOT_READABLE:
			return "FILE NOT READABLE";

		case LoadResult::UNSUPPORTED_CHANNEL_COUNT:
			return "UNSUPPORTED CHANNEL COUNT";

		default:
			return "Unknown load result";
	}
}
