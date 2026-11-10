#include "KdBinaryCacheUtil.h"
#include <compressapi.h>

#pragma comment(lib, "Cabinet.lib")

namespace KdBinaryCache
{
	bool CompressBuffer(const std::vector<uint8_t>& src, std::vector<uint8_t>& dst)
	{
		if (src.empty())
		{
			dst.clear();
			return true;
		}

		COMPRESSOR_HANDLE compressor = nullptr;
		if (!CreateCompressor(COMPRESS_ALGORITHM_XPRESS_HUFF, nullptr, &compressor))
		{
			return false;
		}

		// 必要なバッファサイズを問い合わせる(この呼び出し自体は失敗して良い)
		SIZE_T compressedSize = 0;
		Compress(compressor, const_cast<uint8_t*>(src.data()), src.size(), nullptr, 0, &compressedSize);

		std::vector<uint8_t> buffer(compressedSize);
		SIZE_T actualSize = 0;
		const BOOL ok = Compress(compressor, const_cast<uint8_t*>(src.data()), src.size(),
			buffer.data(), buffer.size(), &actualSize);

		CloseCompressor(compressor);

		if (!ok) { return false; }

		buffer.resize(actualSize);
		dst = std::move(buffer);
		return true;
	}

	bool DecompressBuffer(const std::vector<uint8_t>& src, size_t uncompressedSize, std::vector<uint8_t>& dst)
	{
		if (uncompressedSize == 0)
		{
			dst.clear();
			return true;
		}

		DECOMPRESSOR_HANDLE decompressor = nullptr;
		if (!CreateDecompressor(COMPRESS_ALGORITHM_XPRESS_HUFF, nullptr, &decompressor))
		{
			return false;
		}

		std::vector<uint8_t> buffer(uncompressedSize);
		SIZE_T actualSize = 0;
		const BOOL ok = Decompress(decompressor, const_cast<uint8_t*>(src.data()), src.size(),
			buffer.data(), buffer.size(), &actualSize);

		CloseDecompressor(decompressor);

		if (!ok) { return false; }

		buffer.resize(actualSize);
		dst = std::move(buffer);
		return true;
	}

	bool SaveCompressedFile(const std::string& path, const std::vector<uint8_t>& buffer)
	{
		std::vector<uint8_t> compressed;
		const bool compressedOk = CompressBuffer(buffer, compressed);

		// 圧縮に失敗した場合は非圧縮のまま保存する(致命的にしない)
		const std::vector<uint8_t>& payload = compressedOk ? compressed : buffer;
		const uint64_t uncompressedSize = buffer.size();
		const uint64_t compressedSize = payload.size();
		const uint8_t  isCompressed = compressedOk ? 1 : 0;

		std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
		if (!ofs) { return false; }

		ofs.write(reinterpret_cast<const char*>(&uncompressedSize), sizeof(uncompressedSize));
		ofs.write(reinterpret_cast<const char*>(&compressedSize), sizeof(compressedSize));
		ofs.write(reinterpret_cast<const char*>(&isCompressed), sizeof(isCompressed));
		if (!payload.empty())
		{
			ofs.write(reinterpret_cast<const char*>(payload.data()), payload.size());
		}

		return static_cast<bool>(ofs);
	}

	bool LoadCompressedFile(const std::string& path, std::vector<uint8_t>& outBuffer)
	{
		std::ifstream ifs(path, std::ios::binary);
		if (!ifs) { return false; }

		uint64_t uncompressedSize = 0;
		uint64_t compressedSize = 0;
		uint8_t  isCompressed = 0;

		ifs.read(reinterpret_cast<char*>(&uncompressedSize), sizeof(uncompressedSize));
		ifs.read(reinterpret_cast<char*>(&compressedSize), sizeof(compressedSize));
		ifs.read(reinterpret_cast<char*>(&isCompressed), sizeof(isCompressed));
		if (!ifs) { return false; }

		std::vector<uint8_t> payload(static_cast<size_t>(compressedSize));
		if (!payload.empty())
		{
			ifs.read(reinterpret_cast<char*>(payload.data()), payload.size());
			if (!ifs) { return false; }
		}

		if (!isCompressed)
		{
			outBuffer = std::move(payload);
			return true;
		}

		return DecompressBuffer(payload, static_cast<size_t>(uncompressedSize), outBuffer);
	}

	namespace
	{
		// ディスクキャッシュを使うかどうか(ワーカースレッドから読むためatomic)
		std::atomic<bool> g_diskCacheEnabled{ true };
	}

	bool IsDiskCacheEnabled()
	{
		return g_diskCacheEnabled.load(std::memory_order_relaxed);
	}

	void SetDiskCacheEnabled(bool enabled)
	{
		g_diskCacheEnabled.store(enabled, std::memory_order_relaxed);
	}
}
