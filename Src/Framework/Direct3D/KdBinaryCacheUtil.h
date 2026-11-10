#pragma once
#include <cstdint>

//==========================================================================
// KdBinaryCacheUtil
//
// .kdmcache(モデル)/.kdtcache.dds(テクスチャ)など、独自バイナリキャッシュで
// 共通して使う「汎用圧縮」と「メモリ上でのバイナリ読み書き」をまとめたヘルパー。
//
// 圧縮にはWindows標準のCompression API(<compressapi.h>、追加ライブラリ不要)を
// 使う。中身(頂点・アニメーション・BC圧縮テクスチャ等)は一切変更せず、
// バイト列全体をロスレス圧縮するだけなので画質やモデル形状には影響しない。
//==========================================================================
namespace KdBinaryCache
{
	//----------------------------------------------------------
	// 汎用圧縮(ロスレス)
	//----------------------------------------------------------

	// src を圧縮して dst へ書き出す(失敗時 false。dstは触らない)
	bool CompressBuffer(const std::vector<uint8_t>& src, std::vector<uint8_t>& dst);

	// src(CompressBufferで圧縮したバイト列)を、元のサイズ(uncompressedSize)へ
	// 展開して dst へ書き出す(失敗時 false)
	bool DecompressBuffer(const std::vector<uint8_t>& src, size_t uncompressedSize, std::vector<uint8_t>& dst);

	//----------------------------------------------------------
	// メモリ上でのバイナリ書き込み
	// (POD配列はmemcpy相当で一括書き込みする。仮想関数を持たないPOD構造体
	//  専用。書き込み後、圧縮してからファイルへ保存する用途を想定)
	//----------------------------------------------------------
	class ByteWriter
	{
	public:
		template<typename T>
		void WritePOD(const T& value)
		{
			const uint8_t* p = reinterpret_cast<const uint8_t*>(&value);
			m_buffer.insert(m_buffer.end(), p, p + sizeof(T));
		}

		void WriteString(const std::string& s)
		{
			WritePOD(static_cast<uint32_t>(s.size()));
			m_buffer.insert(m_buffer.end(), s.begin(), s.end());
		}

		template<typename T>
		void WriteVector(const std::vector<T>& v)
		{
			WritePOD(static_cast<uint32_t>(v.size()));
			if (!v.empty())
			{
				const uint8_t* p = reinterpret_cast<const uint8_t*>(v.data());
				m_buffer.insert(m_buffer.end(), p, p + sizeof(T) * v.size());
			}
		}

		const std::vector<uint8_t>& GetBuffer() const { return m_buffer; }

	private:
		std::vector<uint8_t> m_buffer;
	};

	//----------------------------------------------------------
	// メモリ上でのバイナリ読み込み(ByteWriterで書いた内容を読む)
	//----------------------------------------------------------
	class ByteReader
	{
	public:
		ByteReader(const uint8_t* data, size_t size) : m_data(data), m_size(size) {}

		template<typename T>
		bool ReadPOD(T& value)
		{
			if (m_pos + sizeof(T) > m_size) { return false; }
			memcpy(&value, m_data + m_pos, sizeof(T));
			m_pos += sizeof(T);
			return true;
		}

		bool ReadString(std::string& s)
		{
			uint32_t len = 0;
			if (!ReadPOD(len)) { return false; }
			if (m_pos + len > m_size) { return false; }
			s.assign(reinterpret_cast<const char*>(m_data + m_pos), len);
			m_pos += len;
			return true;
		}

		template<typename T>
		bool ReadVector(std::vector<T>& v)
		{
			uint32_t count = 0;
			if (!ReadPOD(count)) { return false; }

			v.resize(count);
			if (count > 0)
			{
				const size_t bytes = sizeof(T) * static_cast<size_t>(count);
				if (m_pos + bytes > m_size) { return false; }
				memcpy(v.data(), m_data + m_pos, bytes);
				m_pos += bytes;
			}
			return true;
		}

	private:
		const uint8_t* m_data = nullptr;
		size_t         m_size = 0;
		size_t         m_pos = 0;
	};

	//----------------------------------------------------------
	// ファイルIO
	//----------------------------------------------------------

	// buffer を圧縮した上で、先頭に [uncompressedSize:8][compressedSize:8] の
	// ヘッダを付けてファイルへ保存する(圧縮に失敗した場合は非圧縮のまま
	// [uncompressedSize == compressedSize] として保存する)
	bool SaveCompressedFile(const std::string& path, const std::vector<uint8_t>& buffer);

	// SaveCompressedFileで保存したファイルを読み込み、展開したバイト列を返す
	// (失敗時 false)
	bool LoadCompressedFile(const std::string& path, std::vector<uint8_t>& outBuffer);

	//----------------------------------------------------------
	// ディスクキャッシュの実行時スイッチ
	//
	// 無効にすると .kdmcache / .kdtcache.dds の読み込みも保存も行わず、
	// 元のglTF/PNGから毎回解析・デコードする経路になる。
	// 同じ実行の中で「キャッシュ有り/無し」のロード時間を測り比べるための
	// もので、既定は有効。ロードはワーカースレッドからも走るためatomicで持つ
	//----------------------------------------------------------
	bool IsDiskCacheEnabled();
	void SetDiskCacheEnabled(bool enabled);
}
