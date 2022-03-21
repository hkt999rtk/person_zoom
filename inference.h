#pragma once

#define INPUT_ORIGINAL	0
#define INPUT_CROP		1
#define INPUT_PADDING	2

using namespace std;
using namespace cv;

class ODInference
{
	protected:
		string kTitle;
		string kModelName;
		int kNumCols;
		int kNumRows;
		int kNumChannels;
		int kMaxImageSize;
		int kImageMode;
		int kCategoryCount;
		int kScoreThreshold;
		int kIouThreshold;
		bool kDefault;
		string kPostProcess;
		vector<string> kCategoryLabels;
		std::unique_ptr<tflite::Interpreter> interpreter;
		tflite::StderrReporter my_error_reporter;
		std::unique_ptr<tflite::FlatBufferModel> model;
		tflite::ops::builtin::BuiltinOpResolver resolver;
		pthread_mutex_t m_mutex;

	public:
		ODInference(string title, int iWidth, int iHeight, int iNumCh,
			int score, int iou, string modelName,
			int numCategory, vector<string> &words);
		virtual ~ODInference();

		void modelSetup();
		string &getModelName() { return kModelName; }
		inline string getTitle() { return kTitle; }
		void detect(Mat &imgIn, Mat &imgOut, int &width, int &height, string &json);
		void detect(Mat &imgIn, Mat &imgOut, int &width, int &height, vector<BoundingBox> &vec);
		void detect(Mat &imgIn, Mat &imgOut, int &width, int &height, string &json, vector<BoundingBox> &vec);
		inline int getScore() { return kScoreThreshold; }
		inline int getIou() { return kIouThreshold; }
		inline bool isDefault() { return kDefault; }
		inline void setDefault() { kDefault = true; }
		inline void setPostProcess(string pp) { kPostProcess = pp; }
		virtual string getClassName(int classId);
};

class MobileNetSSD : public ODInference
{
	public:
		MobileNetSSD(string title, int iWidth, int iHeight, int iNumCh,
			int score, int iou, string modelName,
			int numCategory, vector<string> &words);
};

class InferenceManager
{
	public:
		vector<ODInference *> vec;
		vector<ODInference *> defaultVec;
		int m_defaultCount;

	public:
		InferenceManager(string confName);
		virtual ~InferenceManager();

	public:
		void add(ODInference *od);
		void detectFile(string pi, string po, string modelName, string &json);
		void detect(Mat &imgIn, Mat &imgOut,  string modelName, string &json);
		void detect(Mat &imgIn, Mat &imgOut,  string modelName, vector<BoundingBox> &vec);
		string enumerate();

	private:
		ODInference *findOd(string name);
		ODInference *getDefault();
};

