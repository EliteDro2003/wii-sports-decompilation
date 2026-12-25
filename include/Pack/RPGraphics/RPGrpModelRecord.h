#ifndef RP_GRAPHICS_MODEL_RECORD_H
#define RP_GRAPHICS_MODEL_RECORD_H
#include <Pack/types_pack.h>

#include <egg/math.h>

#include <nw4r/math.h>

//! @addtogroup rp_graphics
//! @{

// Forward declarations
class RPGrpModel;

// NOTE: All names are guesses, except for the constructor and Clear.

/**
 * @brief Recorded pose of a model
 */
struct RPGrpModelRecordFrame {
    //! Local transformation of the model
    nw4r::math::MTX34 rootMtx; // at 0x0
    //! World transformations of the joints
    EGG::Matrix34f* pWorldMtxArray; // at 0x30

    RPGrpModelRecordFrame() {}
};

/**
 * @brief Storage for recorded frames
 */
template <typename T> class RPGrpModelRecorder {
protected:
    //! Number of frames
    u16 mFrameNum; // at 0x0
    //! Recorded frames
    T* mpFrames; // at 0x4

public:
    /**
     * @brief Constructor
     *
     * @param frames Number of frames
     */
    explicit RPGrpModelRecorder(u16 frames);

    /**
     * @brief Destructor
     */
    virtual ~RPGrpModelRecorder() {} // at 0x8

    /**
     * @brief Copies a frame
     *
     * @param[out] rDst Destination frame
     * @param rSrc Source frame
     */
    virtual void Copy(T& rDst,
                      const T& rSrc) const = 0; // at 0xC

    /**
     * @brief Interpolates between two frames
     *
     * @param[out] rDst Destination frame
     * @param rFrame0 First frame
     * @param rFrame1 Second frame
     * @param t Interpolation time
     */
    virtual void Interpolate(T& rDst,
                             const T& rFrame0,
                             const T& rFrame1,
                             f32 t) const = 0; // at 0x10

    /**
     * @brief Resets a frame
     *
     * @param rFrame Frame to reset
     */
    virtual void Clear(T& rFrame) const = 0; // at 0x14

    T& GetFrame(u16 idx) {
        return mpFrames[idx];
    }

    /**
     * @brief Resets all recorded frames
     */
    void ClearAll() {
        for (int i = 0; i < mFrameNum; i++) {
            Clear(mpFrames[i]);
        }
    }

    /**
     * @brief Records a frame
     *
     * @param idx Frame index
     * @param rFrame Frame to record
     */
    void Record(u16 idx, const T& rFrame) {
        Copy(GetFrame(idx), rFrame);
    }

    /**
     * @brief Plays back a frame
     *
     * @param frame Frame time
     * @param[out] rFrame Interpolated frame
     */
    void Play(f32 frame, T& rFrame) {
        u16 curr = static_cast<u16>(frame);
        u16 next = curr + 1;

        if (next >= mFrameNum) {
            next = 0;
        }

        f32 t = frame - static_cast<int>(frame);
        Interpolate(rFrame, GetFrame(curr), GetFrame(next), t);
    }
};

/**
 * @brief Constructor
 *
 * @param frames Number of frames
 */
template <typename T>
RPGrpModelRecorder<T>::RPGrpModelRecorder(const u16 frames)
    : mFrameNum(frames), mpFrames(NULL) {

    mpFrames = new T[frames];
}

/**
 * @brief Storage for recorded frames of a model with joints
 */
class RPGrpModelJointRecorder
    : public RPGrpModelRecorder<RPGrpModelRecordFrame> {
private:
    //! Number of joints
    u16 mJointNum; // at 0xC

public:
    /**
     * @brief Constructor
     *
     * @param frames Number of frames
     * @param joints Number of joints
     */
    RPGrpModelJointRecorder(u16 frames, u16 joints);

    /**
     * @brief Destructor
     */
    virtual ~RPGrpModelJointRecorder() {} // at 0x8

    virtual void Copy(RPGrpModelRecordFrame& rDst,
                      const RPGrpModelRecordFrame& rSrc) const; // at 0xC

    virtual void Interpolate(RPGrpModelRecordFrame& rDst,
                             const RPGrpModelRecordFrame& rFrame0,
                             const RPGrpModelRecordFrame& rFrame1,
                             f32 t) const; // at 0x10

    virtual void Clear(RPGrpModelRecordFrame& rFrame) const; // at 0x14

    u16 GetJointNum() const {
        return mJointNum;
    }
};

/**
 * @brief Model transformation recorder
 */
class RPGrpModelRecord {
private:
    /**
     * @brief Recorder flags
     */
    enum EFlag {
        EFlag_Record = 1 << 0, //!< Record the model's current pose
        EFlag_Play = 1 << 1,   //!< Pose the model using the recorded data
    };

private:
    //! Requests for the next calculation
    u16 mFlags; // at 0x0
    //! Playback time
    f32 mPlayFrame; // at 0x4
    //! Recorded frames
    RPGrpModelJointRecorder* mpRecorder; // at 0x8
    //! Work frame
    RPGrpModelRecordFrame mFrame; // at 0xC
    //! Index of the frame to record
    u16 mRecordFrame; // at 0x40

public:
    /**
     * @brief Constructor
     *
     * @param frames Number of frames
     * @param pModel Owner model
     */
    RPGrpModelRecord(u16 frames, RPGrpModel* pModel);

    /**
     * @brief Destructor
     */
    virtual ~RPGrpModelRecord() {} // at 0x8

    /**
     * @brief Clears the recorded data
     */
    void Clear();

    /**
     * @brief Records or plays back the current frame
     *
     * @param pModel Owner model
     */
    void Calc(RPGrpModel* pModel);

    /**
     * @brief Requests recording of the current pose
     *
     * @param frame Index of the frame to record
     */
    void SetRecord(u16 frame) {
        mFlags |= EFlag_Record;
        mRecordFrame = frame;
    }

    /**
     * @brief Requests playback of the recorded data
     *
     * @param frame Playback time
     */
    void SetPlay(f32 frame) {
        mFlags |= EFlag_Play;
        mPlayFrame = frame;
    }

private:
    /**
     * @brief Gets the number of matrices to record
     *
     * @param pModel Owner model
     */
    static u16 GetMatrixNum(RPGrpModel* pModel);
};

//! @}

#endif
